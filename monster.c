#include "monster.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(SALLES_PAR_PALIER > 0 && PALIERS_MAX >= 0, "Verifier les paliers");

_Static_assert(0 <= MIN_SALLE_NORMALE && MIN_SALLE_NORMALE <= MAX_SALLE_NORMALE,
               "Verifier les limites des salles normales dans monster.h");
_Static_assert(0 <= MIN_GRANDE_SALLE && MIN_GRANDE_SALLE <= MAX_GRANDE_SALLE,
               "Verifier les limites des grandes salles dans monster.h");

// Quatre colonnes. La marche occupe la premiere ligne.
// L'attaque en utilise deux pour le squelette et une pour les autres.
#define LARGEUR_IMAGE      96
#define HAUTEUR_IMAGE      64
#define PIEDS_IMAGE_Y      56
#define TAILLE_REFERENCE   28.0f  // cote de la hitbox a l'echelle d'origine
#define IMAGES_MARCHE      4
#define IMAGES_ATTAQUE     8
#define IMAGE_IMPACT       5     // sixieme pose de l'attaque, lame tendue
#define DUREE_PAS          0.12f
#define DUREE_POSE         0.08f
#define RECHARGE_ATTAQUE   0.20f

// PV et degats de base de chaque type, avant le bonus de niveau
typedef struct { int pv; int degats; } StatsMonstre;
static StatsMonstre stats[NB_TYPES_MONSTRES] = {
    [SQUELETTE] = { PV_SQUELETTE, DEGATS_SQUELETTE },
    [ARCHER]    = { PV_ARCHER,    DEGATS_FLECHE },
    [MAGICIEN]  = { PV_MAGICIEN,  DEGATS_FEU },
};

// Format : type;pv;degats   (1re ligne = en-tete), type = squelette, archer ou magicien
void chargerStatsMonstres(const char *chemin)
{
    FILE *f = fopen(chemin, "r");
    if (f == NULL) {
        TraceLog(LOG_WARNING, "%s introuvable : statistiques par defaut", chemin);
        return;
    }
    const char *noms[NB_TYPES_MONSTRES] = { "squelette", "archer", "magicien" };
    char ligne[128];
    int numero = 0;
    while (fgets(ligne, sizeof ligne, f)) {
        numero++;
        ligne[strcspn(ligne, "\r\n")] = '\0';
        if (numero == 1 || ligne[0] == '\0' || ligne[0] == '#') continue;
        char nom[32];
        int pv, degats;
        if (sscanf(ligne, "%31[^;];%d;%d", nom, &pv, &degats) != 3 || pv <= 0 || degats < 0) {
            TraceLog(LOG_WARNING, "%s, ligne %d ignoree", chemin, numero);
            continue;
        }
        for (int t = 0; t < NB_TYPES_MONSTRES; t++)
            if (strcmp(nom, noms[t]) == 0) stats[t] = (StatsMonstre){ pv, degats };
    }
    fclose(f);
}

static void appliquerStats(Monster *m, int palier)
{
    m->pvMax = (int)lroundf(stats[m->type].pv * (1.0f + GAIN_PV_PALIER * palier));
    m->pv = m->pvMax;
    m->degats = (int)lroundf(stats[m->type].degats * (1.0f + GAIN_DEGATS_PALIER * palier));
}

void renforcerMonstres(Room *salle, int palier)
{
    for (int i = 0; i < salle->nbMonstres; i++) appliquerStats(&salle->monstres[i], palier);
}

// Textures partagees entre toutes les salles.
static Texture2D chargerPixelArt(const char *nom)
{
    Texture2D texture = LoadTexture(nom);
    if (IsTextureValid(texture)) SetTextureFilter(texture, TEXTURE_FILTER_POINT);
    return texture;
}

TexturesMonstres chargerTexturesMonstres(void)
{
    TexturesMonstres t = {0};
    t.personnages[SQUELETTE] = chargerPixelArt(IMAGE_MONSTRE);
    t.personnages[ARCHER] = chargerPixelArt("assets/archer.png");
    t.personnages[MAGICIEN] = chargerPixelArt("assets/magicien.png");
    t.fleche = chargerPixelArt("assets/fleche.png");
    t.feu = chargerPixelArt("assets/feu.png");
    return t;
}

void libererTexturesMonstres(TexturesMonstres *t)
{
    for (int i = 0; i < NB_TYPES_MONSTRES; i++) {
        if (IsTextureValid(t->personnages[i])) UnloadTexture(t->personnages[i]);
    }
    if (IsTextureValid(t->fleche)) UnloadTexture(t->fleche);
    if (IsTextureValid(t->feu)) UnloadTexture(t->feu);
    *t = (TexturesMonstres){0};
}

// Les portes sont du sol. On limite le carre aux bords interieurs, meme devant une porte.
static void resterDansLaSalle(Monster *m)
{
    float marge = TAILLE_MONSTRE / 2.0f;
    Rectangle zone = m->interieur;
    m->centre.x = fmaxf(zone.x + marge, fminf(m->centre.x, zone.x + zone.width - marge));
    m->centre.y = fmaxf(zone.y + marge, fminf(m->centre.y, zone.y + zone.height - marge));
}

// Tirer un seul axe par trajet et garder l'autre coordonnee fixe.
static Vector2 destinationAleatoire(const Monster *m)
{
    Rectangle zone = m->interieur;
    Vector2 cible = m->centre;
    int marge = (TAILLE_MONSTRE + 1) / 2;
    if (GetRandomValue(0, 1) == 0) {
        cible.x = GetRandomValue((int)zone.x + marge, (int)(zone.x + zone.width) - marge);
    } else {
        cible.y = GetRandomValue((int)zone.y + marge, (int)(zone.y + zone.height) - marge);
    }
    return cible;
}

static int nombreMonstres(const Room *salle)
{
    int surface = (salle->width - 2) * (salle->height - 2);
    int sMin = (ROOM_MIN_W - 2) * (ROOM_MIN_H - 2);
    int sMax = (ROOM_MAX_W - 2) * (ROOM_MAX_H - 2);
    bool grande = surface >= SEUIL_GRANDE_SALLE;
    int minimum = grande ? MIN_GRANDE_SALLE : MIN_SALLE_NORMALE;
    int maximum = grande ? MAX_GRANDE_SALLE : MAX_SALLE_NORMALE;

    // La chance d'ajouter un squelette passe de 20 % a 65 % selon la surface.
    int chance = 20;
    if (sMax > sMin) chance += 45 * (surface - sMin) / (sMax - sMin);
    int nombre = minimum;
    for (int i = minimum; i < maximum; i++) {
        if (GetRandomValue(1, 100) <= chance) nombre++;
    }
    return nombre;
}

void peuplerSalle(Room *salle)
{
    if (salle->monstres || (salle->gx == 0 && salle->gy == 0)) return;

    // Garder deux rangees de sol libres devant chaque mur et chaque entree.
    Vector2 cases[CELL_W * CELL_H];
    int libres = 0;
    for (int y = salle->y + 3; y < salle->y + salle->height - 3; y++) {
        for (int x = salle->x + 3; x < salle->x + salle->width - 3; x++) {
            int lx = x - salle->gx * CELL_W;
            int ly = y - salle->gy * CELL_H;
            if (salle->tiles[ly][lx] != TILE_FLOOR) continue;
            cases[libres++] = (Vector2){ (x + 0.5f) * TILE_SIZE, (y + 0.5f) * TILE_SIZE };
        }
    }

    int n = nombreMonstres(salle);
    if (!libres || !n) return;
    // Preparer les renforts sur des cases libres. Ils ne sont ni dessines
    // ni solides tant que la salle n'a pas ete decouverte.
    int capacite = n + BONUS_MONSTRES_MAX;
    salle->monstres = calloc(capacite, sizeof(Monster));
    if (!salle->monstres) {
        TraceLog(LOG_WARNING, "Impossible de creer les monstres de la salle");
        return;
    }

    Rectangle interieur = {
        (salle->x + 1) * TILE_SIZE, (salle->y + 1) * TILE_SIZE,
        (salle->width - 2) * TILE_SIZE, (salle->height - 2) * TILE_SIZE
    };
    float ecart = fmaxf(2 * TILE_SIZE, TAILLE_MONSTRE);
    int archers = 0, magiciens = 0;
    while (salle->nbMonstres < capacite && libres > 0) {
        Monster *m = &salle->monstres[salle->nbMonstres++];
        // Un combattant de melee, puis un ennemi a distance si possible.
        // On remplace des places existantes sans augmenter la population.
        int tirage = GetRandomValue(0, 99);
        m->type = SQUELETTE;
        if (salle->nbMonstres == 2) m->type = tirage < 60 ? ARCHER : MAGICIEN;
        if (salle->nbMonstres > 2) {
            if (tirage < 25 && magiciens == 0) m->type = MAGICIEN;
            else if (tirage >= 25 && tirage < 60 && archers < 2) m->type = ARCHER;
        }
        if (m->type == ARCHER) archers++;
        if (m->type == MAGICIEN) {
            magiciens++;
            m->prochainSaut = GetRandomValue(TP_MIN_MS, TP_MAX_MS) / 1000.0f;
        }
        appliquerStats(m, 0);   // niveau applique a la decouverte de la salle
        m->restePas = (float)((salle->nbMonstres * 13) % 32);
        m->centre = cases[GetRandomValue(0, libres - 1)];
        m->interieur = interieur;
        m->regardeAGauche = GetRandomValue(0, 1) != 0;
        m->destination = destinationAleatoire(m);
        m->etat = MONSTRE_REPOS;

        // Ecarter les cases trop proches du dernier choix, sans retirage infini.
        int restantes = 0;
        for (int i = 0; i < libres; i++) {
            if (fabsf(cases[i].x - m->centre.x) < ecart &&
                fabsf(cases[i].y - m->centre.y) < ecart) continue;
            cases[restantes++] = cases[i];
        }
        libres = restantes;
    }
    if (salle->nbMonstres > n) {
        salle->reserve = salle->nbMonstres - n;
        salle->nbMonstres = n;
    }
}

void blesserMonstre(Monster *m, int degats)
{
    if (m->pv <= 0 || degats <= 0) return;

    m->pv -= degats;

    if (m->pv < 0)
        m->pv = 0;
}

// Atteindre exactement la cible, meme si le dernier pas est plus court.
static float avancerVers(float position, float cible, float pas)
{
    float ecart = cible - position;
    if (fabsf(ecart) <= pas) return cible;
    return position + copysignf(pas, ecart);
}

static void patrouiller(Monster *m, float dt)
{
    if (m->centre.x == m->destination.x && m->centre.y == m->destination.y) {
        m->destination = destinationAleatoire(m);
    }

    float pas = VITESSE_PATROUILLE * dt;
    // Avancer sur un seul axe, meme si la cible est decalee sur les deux.
    float dx = m->destination.x - m->centre.x;
    float dy = m->destination.y - m->centre.y;
    if (fabsf(dx) > fabsf(dy)) {
        m->regardeAGauche = dx < 0.0f;
        m->centre.x = avancerVers(m->centre.x, m->destination.x, pas);
    } else {
        m->centre.y = avancerVers(m->centre.y, m->destination.y, pas);
    }
}

void updateMonster(Monster *m, Vector2 piedsJoueur, float dt)
{
    // La direction du coup est fixee au debut du geste. Le joueur peut esquiver.
    if (m->etat == MONSTRE_ATTAQUE) return;

    float dx = piedsJoueur.x - m->centre.x;
    float dy = piedsJoueur.y - m->centre.y;
    float distance = hypotf(dx, dy);

    // Les ennemis a distance voient dans toutes les directions dans leur salle.
    if (m->type != SQUELETTE) {
        float rayon = m->type == ARCHER ? VISION_ARCHER : PORTEE_MAGIE;
        if (distance > rayon || !CheckCollisionPointRec(piedsJoueur, m->interieur)) {
            patrouiller(m, dt);
            return;
        }
        if (dx != 0.0f) m->regardeAGauche = dx < 0.0f;
        if (m->type == ARCHER && distance > PORTEE_ARCHER) {
            float pas = fminf(APPROCHE_ARCHER * dt, distance - PORTEE_ARCHER);
            m->centre.x += dx / distance * pas;
            m->centre.y += dy / distance * pas;
            resterDansLaSalle(m);
        }
        m->destination = m->centre;
        return;
    }

    // Angle mort de 90 degres centre dans le dos du squelette.
    // A 45 degres de l'axe arriere, le joueur est encore visible.
    float versLeDos = m->regardeAGauche ? dx : -dx;
    bool joueurDansLeDos = versLeDos > fabsf(dy);
    bool joueurDetecte = !joueurDansLeDos && distance < RAYON_DETECTION &&
                         CheckCollisionPointRec(piedsJoueur, m->interieur);

    if (joueurDetecte) {
        // Se tourner vers le joueur seulement apres l'avoir repere sur le cote.
        if (dx != 0.0f) m->regardeAGauche = dx < 0.0f;

        // Le blocage physique dans collision.c arrete le monstre au contact.
        if (distance > 0.0f) {
            float pas = fminf(VITESSE_POURSUITE * dt, distance);
            m->centre.x += dx / distance * pas;
            m->centre.y += dy / distance * pas;
        }
        resterDansLaSalle(m);

        // La prochaine patrouille partira de la position de fin de poursuite.
        m->destination = m->centre;
    } else {
        patrouiller(m, dt);
    }
}

bool animerMonstre(Monster *m, bool aBouge, bool peutToucher, float dt, float cadence)
{
    if (m->etat == MONSTRE_ATTAQUE) {
        float precedent = m->tempsAnimation;
        m->tempsAnimation += dt * cadence;
        const float impact = IMAGE_IMPACT * DUREE_POSE;

        // Un seul test par coup, meme quand une image dure longtemps.
        if (precedent < impact && m->tempsAnimation >= impact) {
            // Afficher la pose d'impact au moins une image en cas de ralentissement.
            if (m->tempsAnimation >= impact + DUREE_POSE) m->tempsAnimation = impact;
            return peutToucher;
        }
        if (m->tempsAnimation >= IMAGES_ATTAQUE * DUREE_POSE) {
            m->etat = MONSTRE_REPOS;
            m->tempsAnimation = 0.0f;
            m->recharge = RECHARGE_ATTAQUE;
        }
        return false;
    }

    m->recharge = fmaxf(0.0f, m->recharge - dt * cadence);
    if (peutToucher && m->recharge == 0.0f) {
        m->etat = MONSTRE_ATTAQUE;
        m->tempsAnimation = 0.0f;
    } else {
        animerDeplacement(m, aBouge, dt);
    }
    return false;
}

void animerDeplacement(Monster *m, bool aBouge, float dt)
{
    if (aBouge) {
        m->etat = MONSTRE_MARCHE;
        m->tempsAnimation = fmodf(m->tempsAnimation + dt, IMAGES_MARCHE * DUREE_PAS);
    } else {
        m->etat = MONSTRE_REPOS;
        m->tempsAnimation = 0.0f;
    }
}

void drawMonster(const Monster *m, Texture2D texture)
{
    float taille = TAILLE_MONSTRE;
    if (!IsTextureValid(texture)) {
        Rectangle carre = {
            m->centre.x - taille / 2, m->centre.y - taille / 2,
            taille, taille
        };
        DrawRectangleRec(carre, RED);
        return;
    }

    int image = IMAGES_MARCHE;  // la premiere pose de l'attaque sert aussi au repos
    if (m->etat == MONSTRE_MARCHE) {
        image = (int)(m->tempsAnimation / DUREE_PAS) % IMAGES_MARCHE;
    } else if (m->etat == MONSTRE_ATTAQUE) {
        if (m->type == SQUELETTE) {
            image += (int)(m->tempsAnimation / DUREE_POSE);
        } else {
            // Les 4 poses du bas correspondent au repos, a la preparation,
            // a la visee (ou incantation) et au declenchement.
            float duree = m->type == ARCHER ? PREPARATION_TIR : ALERTE_FEU;
            if (m->tempsAnimation >= duree) image += 3;
            else if (m->tempsAnimation >= duree * 0.40f) image += 2;
            else image += 1;
        }
    }

    Rectangle source = {
        (image % 4) * LARGEUR_IMAGE, (image / 4) * HAUTEUR_IMAGE,
        LARGEUR_IMAGE, HAUTEUR_IMAGE
    };
    if (m->regardeAGauche) source.width = -source.width;

    // Garder les 96 x 64 pixels de la source. Seule la destination change de taille.
    const float echelle = taille / TAILLE_REFERENCE;
    const float largeur = LARGEUR_IMAGE * echelle;
    const float hauteur = HAUTEUR_IMAGE * echelle;

    // Aligner les pieds du dessin sur le bas de la hitbox, meme en pleine attaque.
    const float piedsY = m->centre.y + taille / 2.0f;
    Rectangle dest = {
        m->centre.x - largeur / 2.0f, piedsY - PIEDS_IMAGE_Y * echelle,
        largeur, hauteur
    };
    DrawEllipse((int)m->centre.x, (int)piedsY, 13 * echelle, 3 * echelle, Fade(BLACK, 0.35f));
    float opacite = 1.0f - 0.75f * (m->portail / DUREE_PORTAIL);
    DrawTexturePro(texture, source, dest, (Vector2){0, 0}, 0.0f, Fade(WHITE, opacite));

    // Petite barre de vie, seulement quand le monstre est blesse
    if (m->pv > 0 && m->pv < m->pvMax) {
        float l = 24.0f, x = m->centre.x - l / 2.0f, y = piedsY - 44.0f * echelle;
        DrawRectangle((int)x - 1, (int)y - 1, (int)l + 2, 5, (Color){ 20, 12, 24, 220 });
        DrawRectangle((int)x, (int)y, (int)(l * m->pv / m->pvMax), 3, (Color){ 230, 60, 60, 255 });
    }
}
