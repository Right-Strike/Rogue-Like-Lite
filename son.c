#include "son.h"
#include "raylib.h"
#include <math.h>

#define VOIX 3   // plusieurs attaques peuvent se chevaucher
#define CHEMIN "assets/sons/"

typedef struct {
    Music piste;
    bool enLecture;
} Piste;

typedef struct {
    bool pret;
    Piste exploration, combat;
    Sound sons[NB_SONS][VOIX];
    int voix[NB_SONS];
    float restantCombat, fondu;
    int pas, pasMonstres;
    float restePas, pausePasMonstres, pauseMort;
} Mixage;

static Mixage mix;

static Piste chargerPiste(const char *chemin)
{
    Piste p = {0};
    p.piste = LoadMusicStream(chemin);
    p.piste.looping = true;
    if (!IsMusicValid(p.piste)) TraceLog(LOG_WARNING, "Musique absente : %s", chemin);
    return p;
}

void initialiserSon(void)
{
    if (mix.pret) return;
    InitAudioDevice();
    if (!IsAudioDeviceReady()) {
        TraceLog(LOG_WARNING, "Audio indisponible, poursuite sans son");
        return;
    }
    mix.pret = true;
    mix.exploration = chargerPiste(CHEMIN "REMIX_Benger.wav");
    mix.combat = chargerPiste(CHEMIN "musique_remix.wav");
    const char *fichiers[NB_SONS] = {
        CHEMIN "sword.wav", CHEMIN "flechesquelette.wav", CHEMIN "magefeu.wav",
        CHEMIN "sonsquelettemort.wav", CHEMIN "sonpas1.wav", CHEMIN "sonpas2.wav",
        CHEMIN "sonpas3.wav", CHEMIN "sonpas4.wav"
    };
    for (int id = 0; id < NB_SONS; id++) {
        mix.sons[id][0] = LoadSound(fichiers[id]);
        if (!IsSoundValid(mix.sons[id][0])) {
            TraceLog(LOG_WARNING, "Bruit absent : %s", fichiers[id]);
            continue;
        }
        // Un alias partage les echantillons, avec sa propre tete de lecture.
        for (int v = 1; v < VOIX; v++)
            mix.sons[id][v] = LoadSoundAlias(mix.sons[id][0]);
    }
}

static void lire(Piste *p, bool active, float volume)
{
    if (!IsMusicValid(p->piste)) return;
    if (active) {
        SetMusicVolume(p->piste, volume);
        if (!p->enLecture) PlayMusicStream(p->piste);
        UpdateMusicStream(p->piste);
    } else if (p->enLecture) {
        StopMusicStream(p->piste);
    }
    p->enLecture = active;
}

// Un nouvel assaut prolonge le combat sans relancer le morceau a chaque coup.
void actualiserMusique(bool attaqueEnnemie, float dt)
{
    if (!mix.pret) return;
    mix.pausePasMonstres = fmaxf(0, mix.pausePasMonstres - dt);
    mix.pauseMort = fmaxf(0, mix.pauseMort - dt);
    if (attaqueEnnemie) mix.restantCombat = CALME_APRES_COMBAT;
    else mix.restantCombat = fmaxf(0, mix.restantCombat - dt);

    bool combat = mix.restantCombat > 0 && IsMusicValid(mix.combat.piste);
    if (combat) mix.fondu = fminf(1, mix.fondu + dt / FONDU_COMBAT);
    else mix.fondu = fmaxf(0, mix.fondu - dt / FONDU_EXPLORATION);

    // L'exploration avance en silence pendant le combat et reprend sans coupure.
    float angle = mix.fondu * (PI / 2);
    lire(&mix.exploration, true, VOLUME_EXPLORATION * fmaxf(0, cosf(angle)));
    lire(&mix.combat, combat || mix.fondu > 0, VOLUME_COMBAT * sinf(angle));
}

static void jouer(Bruit id, float volume, float hauteur)
{
    if (!mix.pret) return;
    int v = mix.voix[id];
    Sound s = mix.sons[id][v];
    if (!IsSoundValid(s)) s = mix.sons[id][0];
    if (!IsSoundValid(s)) return;
    mix.voix[id] = (v + 1) % VOIX;
    SetSoundVolume(s, volume);
    SetSoundPitch(s, hauteur);
    PlaySound(s);
}

void jouerBruit(Bruit id)
{
    if (!mix.pret) return;
    switch (id) {
        case SON_EPEE:   jouer(id, VOLUME_EPEE, 1); break;
        case SON_FLECHE: jouer(id, VOLUME_FLECHE, 1); break;
        case SON_FEU:    jouer(id, VOLUME_FEU, 1); break;
        case SON_MORT:
            // Un groupe touche au meme instant produit un seul craquement.
            if (mix.pauseMort <= 0) jouer(id, VOLUME_MORT, 1);
            mix.pauseMort = 0.05f;
            break;
        default: break;
    }
}

// Le trajet mesure le deplacement reel apres les collisions.
void pasJoueur(float trajet)
{
    if (!mix.pret || trajet <= 0.001f) return;
    mix.restePas -= trajet;
    if (mix.restePas <= 0) {
        jouer((Bruit)(PAS_1 + mix.pas), VOLUME_PAS, 1);
        mix.pas = (mix.pas + 1) % 4;
        mix.restePas = 48.0f;
    }
}

void pasEnnemi(float *reste, float trajet, float distance)
{
    if (!mix.pret || trajet <= 0.001f) return;
    *reste -= trajet;
    if (*reste > 0) return;
    *reste = 32.0f;
    float presence = 1 - distance / 320.0f;
    if (presence <= 0 || mix.pausePasMonstres > 0) return;
    jouer((Bruit)(PAS_1 + mix.pasMonstres), VOLUME_PAS_ENNEMI * presence, 0.86f);
    mix.pasMonstres = (mix.pasMonstres + 1) % 4;
    mix.pausePasMonstres = 0.095f;
}

void arreterSon(void)
{
    if (!mix.pret) return;
    lire(&mix.exploration, false, 0);
    lire(&mix.combat, false, 0);
    for (int i = 0; i < NB_SONS; i++)
        for (int v = 0; v < VOIX; v++)
            if (IsSoundValid(mix.sons[i][v])) StopSound(mix.sons[i][v]);
    mix.restantCombat = mix.fondu = mix.pauseMort = mix.pausePasMonstres = mix.restePas = 0;
    mix.pas = mix.pasMonstres = 0;
}

void libererSon(void)
{
    if (!mix.pret) return;
    arreterSon();
    for (int i = 0; i < NB_SONS; i++) {
        for (int v = 1; v < VOIX; v++) {
            if (IsSoundValid(mix.sons[i][v])) UnloadSoundAlias(mix.sons[i][v]);
        }
        if (IsSoundValid(mix.sons[i][0])) UnloadSound(mix.sons[i][0]);
    }
    if (IsMusicValid(mix.exploration.piste)) UnloadMusicStream(mix.exploration.piste);
    if (IsMusicValid(mix.combat.piste)) UnloadMusicStream(mix.combat.piste);
    CloseAudioDevice();
    mix = (Mixage){0};
}
