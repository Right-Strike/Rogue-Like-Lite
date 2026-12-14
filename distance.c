#include "distance.h"
#include "son.h"

#include <math.h>

#define APRES_TIR 0.18f
#define RAYON_FLECHE 3.0f

static Vector2 centreJoueur(const Player *p)
{
    return (Vector2){p->rect.x + p->rect.width / 2, p->rect.y + p->rect.height / 2};
}

static float distanceEntre(Vector2 a, Vector2 b)
{
    return hypotf(b.x - a.x, b.y - a.y);
}

static void tirer(Tirs *tirs, const Monster *m, Vector2 cible)
{
    if (tirs->nombre >= MAX_FLECHES) return;
    float d = distanceEntre(m->centre, cible);
    if (d < 0.001f) return;
    Vector2 dir = {(cible.x - m->centre.x) / d, (cible.y - m->centre.y) / d};
    Fleche *f = &tirs->liste[tirs->nombre++];
    f->direction = dir;  // Figee a la sortie de l'arc.
    f->position = (Vector2){m->centre.x + dir.x * 13, m->centre.y + dir.y * 13};
    f->salle = m->interieur;
    f->degats = m->degats;
    jouerBruit(SON_FLECHE);
}

static void interrompre(Monster *m)
{
    if (m->type != SQUELETTE && m->etat == MONSTRE_ATTAQUE) {
        m->etat = MONSTRE_REPOS;
        m->tempsAnimation = 0;
        m->recharge = 0.5f;
    }
}

void actualiserTirs(Tirs *tirs, Dungeon *d, Room *salle, Player *joueur,
                     Vector2 anciensPieds, float dt)
{
    // Memoriser un indice et non un pointeur dans le tableau realloue par le donjon.
    int index = salle ? (int)(salle - d->rooms) : -1;
    if (index != tirs->indexSalle) {
        if (tirs->indexSalle >= 0 && tirs->indexSalle < d->nbRooms) {
            Room *ancienne = &d->rooms[tirs->indexSalle];
            for (int i = 0; i < ancienne->nbMonstres; i++) interrompre(&ancienne->monstres[i]);
        }
        tirs->indexSalle = index;
        tirs->nombre = 0;
    }

    Vector2 pieds = centreJoueur(joueur);
    float trajet = VITESSE_FLECHE * dt;
    // Petits pas sur la trajectoire de la fleche ET celle du joueur.
    // Ainsi une image lente ne permet pas de traverser le joueur sans le toucher.
    int pas = (int)ceilf((trajet + distanceEntre(anciensPieds, pieds)) / RAYON_FLECHE);
    if (pas < 1) pas = 1;
    int restantes = 0;
    for (int i = 0; i < tirs->nombre; i++) {
        Fleche f = tirs->liste[i];
        if (!CheckCollisionPointRec(pieds, f.salle)) continue;
        Vector2 depart = f.position;
        bool active = true;
        for (int j = 0; j <= pas; j++) {
            float t = (float)j / pas;
            f.position.x = depart.x + f.direction.x * trajet * t;
            f.position.y = depart.y + f.direction.y * trajet * t;
            if (!CheckCollisionPointRec(f.position, f.salle) ||
                isSolid(d, (int)floorf(f.position.x / TILE_SIZE),
                           (int)floorf(f.position.y / TILE_SIZE))) {
                active = false;
                break;
            }
            Rectangle zone = joueur->rect;
            zone.x += (anciensPieds.x - pieds.x) * (1 - t);
            zone.y += (anciensPieds.y - pieds.y) * (1 - t);
            if (CheckCollisionCircleRec(f.position, RAYON_FLECHE, zone)) {
                blesserJoueur(joueur, f.degats);
                active = false;
                break;
            }
        }
        if (active) tirs->liste[restantes++] = f;
    }
    tirs->nombre = restantes;
}

// Tirage uniforme parmi les cases libres, sans boucle de tentatives illimitee.
static void teleporter(Monster *m, const Room *salle, Vector2 pieds)
{
    int nb = 0;
    Vector2 choix = m->centre;
    for (int y = salle->y + 2; y < salle->y + salle->height - 2; y++) {
        for (int x = salle->x + 2; x < salle->x + salle->width - 2; x++) {
            if (salle->tiles[y - salle->gy * CELL_H][x - salle->gx * CELL_W] != TILE_FLOOR) continue;
            Vector2 cible = {(x + 0.5f) * TILE_SIZE, (y + 0.5f) * TILE_SIZE};
            float marge = TAILLE_MONSTRE / 2.0f;
            Rectangle z = m->interieur;
            if (cible.x - marge < z.x || cible.y - marge < z.y ||
                cible.x + marge > z.x + z.width || cible.y + marge > z.y + z.height) continue;
            if (distanceEntre(cible, pieds) < 3 * TILE_SIZE ||
                distanceEntre(cible, m->centre) < 3 * TILE_SIZE) continue;
            bool libre = true;
            for (int i = 0; i < salle->nbMonstres; i++) {
                const Monster *autre = &salle->monstres[i];
                float ecart = fmaxf(1.5f * TILE_SIZE, TAILLE_MONSTRE);
                if (autre != m && fabsf(autre->centre.x - cible.x) < ecart &&
                    fabsf(autre->centre.y - cible.y) < ecart) {
                    libre = false;
                    break;
                }
            }
            if (!libre) continue;
            nb++;
            if (GetRandomValue(1, nb) == 1) choix = cible;
        }
    }
    m->prochainSaut = GetRandomValue(TP_MIN_MS, TP_MAX_MS) / 1000.0f;
    if (nb == 0) return;
    m->origineSaut = m->centre;
    m->centre = choix;
    m->destination = choix;
    m->regardeAGauche = pieds.x < choix.x;
    m->portail = DUREE_PORTAIL;
    m->recharge = fmaxf(m->recharge, DUREE_PORTAIL);
    m->etat = MONSTRE_REPOS;
    m->tempsAnimation = 0;
}

void actualiserDistance(Monster *m, Room *salle, Tirs *tirs, Player *joueur,
                        Vector2 pieds, bool aBouge, float dt, float cadence)
{
    bool archer = m->type == ARCHER;
    float attente = archer ? PREPARATION_TIR : ALERTE_FEU;
    float suite = archer ? APRES_TIR : DUREE_FLAMMES;
    float portee = archer ? PORTEE_ARCHER : PORTEE_MAGIE;
    bool dedans = CheckCollisionPointRec(pieds, m->interieur);
    bool aPortee = dedans && distanceEntre(pieds, m->centre) <= portee + 0.001f;
    m->portail = fmaxf(0, m->portail - dt);
    if (!archer) m->prochainSaut -= dt;
    if (!dedans) interrompre(m);

    if (m->etat == MONSTRE_ATTAQUE) {
        float avant = m->tempsAnimation;
        m->tempsAnimation += dt * cadence;
        if (archer && avant < attente) m->regardeAGauche = pieds.x < m->centre.x;

        if (avant < attente && m->tempsAnimation >= attente) {
            // Le tir vise la position au lacher. Le sort utilise la position
            // memorisee quand l'alerte est apparue.
            if (archer) {
                if (aPortee) tirer(tirs, m, pieds);
                else { interrompre(m); return; }
            } else {
                jouerBruit(SON_FEU); // le sort explose meme en cas d'esquive
                if (distanceEntre(pieds, m->cibleFeu) <= RAYON_FEU)
                    blesserJoueur(joueur, m->degats);
            }
            if (m->tempsAnimation >= attente + suite) m->tempsAnimation = attente;
        }
        if (m->tempsAnimation >= attente + suite) {
            m->etat = MONSTRE_REPOS;
            m->tempsAnimation = 0;
            m->recharge = archer ? RECHARGE_TIR : RECHARGE_FEU;
        }
        return;
    }

    m->recharge = fmaxf(0, m->recharge - dt * cadence);
    if (!archer && m->prochainSaut <= 0) {
        teleporter(m, salle, pieds);
    } else if (aPortee && m->recharge <= 0) {
        m->etat = MONSTRE_ATTAQUE;
        m->tempsAnimation = 0;
        m->regardeAGauche = pieds.x < m->centre.x;
        if (!archer) m->cibleFeu = pieds;
    } else {
        animerDeplacement(m, aBouge, dt);
    }
}

static void dessinerPortail(Vector2 centre, float temps)
{
    float t = 1 - temps / DUREE_PORTAIL;
    Color mauve = Fade((Color){200, 105, 255, 255}, 1 - t);
    DrawEllipse((int)centre.x, (int)centre.y + 8, 18 - 8*t, 5 - 2*t, mauve);
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 6 + t * 3;
        float r = 9 + t * 12;
        float h = 8 - t * (22 + (i % 3) * 10);
        DrawRectangle((int)(centre.x + cosf(a)*r), (int)(centre.y + sinf(a)*5 + h),
                      3, 3, i%2 ? mauve : Fade(RAYWHITE, 1-t));
    }
}

void dessinerEffetsSol(const Room *salle)
{
    if (!salle) return;
    for (int i = 0; i < salle->nbMonstres; i++) {
        const Monster *m = &salle->monstres[i];
        if (m->type != MAGICIEN) continue;
        if (m->portail > 0) {
            dessinerPortail(m->origineSaut, m->portail);
            dessinerPortail(m->centre, m->portail);
        }
        if (m->etat != MONSTRE_ATTAQUE) continue;
        Vector2 c = m->cibleFeu;
        float t = fminf(1, m->tempsAnimation / ALERTE_FEU);
        float r = RAYON_FEU;
        // La bordure fixe indique la zone exacte. Le cercle interne la rejoint a l'impact.
        float pulsation = 0.5f + 0.5f * cosf(6*PI*t);
        DrawCircleV(c, r, Fade((Color){255,45,17,255}, 0.20f + 0.18f*pulsation));
        DrawRing(c, r-2, r, 0, 360, 48, (Color){255,85,18,255});
        if (t < 1) {
            DrawRing(c, r*t, r*t+1.5f, 0, 360, 48, (Color){255,226,91,255});
            for (int k = 0; k < 8; k++) {
                float a = k*PI/4 + t*PI/2;
                DrawRectangle((int)(c.x + cosf(a)*r)-2, (int)(c.y + sinf(a)*r)-2, 4, 4, GOLD);
            }
        }
    }
}

void dessinerEffetsDistance(const Room *salle, const Tirs *tirs,
                            const TexturesMonstres *textures)
{
    if (!salle) return;
    for (int i = 0; i < salle->nbMonstres; i++) {
        const Monster *m = &salle->monstres[i];
        if (m->type != MAGICIEN || m->etat != MONSTRE_ATTAQUE ||
            m->tempsAnimation < ALERTE_FEU) continue;
        float t = (m->tempsAnimation - ALERTE_FEU) / DUREE_FLAMMES;
        int pose = (int)fminf(3, t * 4);
        Vector2 c = m->cibleFeu;
        if (IsTextureValid(textures->feu)) {
            float e = RAYON_FEU/26.0f;
            Rectangle src = {64*pose,0,64,64};
            Rectangle dest = {c.x,c.y,64*e,64*e};
            DrawTexturePro(textures->feu, src, dest, (Vector2){32*e,48*e}, 0, WHITE);
        } else DrawCircleV(c, RAYON_FEU, Fade(ORANGE, 0.75f));
    }

    for (int i = 0; i < tirs->nombre; i++) {
        const Fleche *f = &tirs->liste[i];
        float angle = atan2f(f->direction.y, f->direction.x) * RAD2DEG;
        DrawEllipse((int)f->position.x, (int)f->position.y, 5, 2, Fade(BLACK, 0.32f));
        Vector2 pointe = {f->position.x, f->position.y - 7};
        if (IsTextureValid(textures->fleche)) {
            Rectangle dest = {pointe.x, pointe.y, 26, 6.5f};
            DrawTexturePro(textures->fleche, (Rectangle){0,0,32,8}, dest,
                           (Vector2){25,3.25f}, angle, WHITE);
        } else DrawCircleV(pointe, RAYON_FLECHE, GOLD);
    }
}
