#include "collision.h"
#include "son.h"
#include "bris.h"
#include "objets.h"

#include <float.h>
#include <math.h>
#include <stddef.h>

// Ecart laisse par la resolution physique pour eviter les chevauchements.
#define MARGE_CONTACT 0.0005f

static Rectangle hitboxMonstre(const Monster *m)
{
    float demiTaille = TAILLE_MONSTRE / 2.0f;
    return (Rectangle){
        m->centre.x - demiTaille, m->centre.y - demiTaille,
        TAILLE_MONSTRE, TAILLE_MONSTRE
    };
}

// La correction en X peut changer les tuiles rencontrees en Y pres d'une porte.
// Les pieds sont plus petits qu'une tuile, leurs quatre coins suffisent.
static bool piedsSurLeSol(const Dungeon *d, Rectangle pieds)
{
    int gauche = (int)floorf(pieds.x / TILE_SIZE);
    int droite = (int)floorf((pieds.x + pieds.width - 0.01f) / TILE_SIZE);
    int haut = (int)floorf(pieds.y / TILE_SIZE);
    int bas = (int)floorf((pieds.y + pieds.height - 0.01f) / TILE_SIZE);
    return !isSolid(d, gauche, haut) && !isSolid(d, droite, haut) &&
           !isSolid(d, gauche, bas) && !isSolid(d, droite, bas);
}

// La conversion entre le centre et le coin du monstre peut arrondir un contact
// vers l'interieur. Laisser une fraction de pixel, sans jamais repousser l'objet.
static float auContact(float depart, float cible, float taille, float obstacle, float largeur)
{
    if (cible > depart) return fmaxf(depart, obstacle - taille - MARGE_CONTACT);
    return fminf(depart, obstacle + largeur + MARGE_CONTACT);
}

// Une case de la grille contient sa salle et les couloirs qui y menent.
static Room *salleDuJoueur(Dungeon *d, Vector2 pieds)
{
    int gx = (int)floorf(pieds.x / (CELL_W * TILE_SIZE));
    int gy = (int)floorf(pieds.y / (CELL_H * TILE_SIZE));
    int index = findRoom(d, gx, gy);
    return index < 0 ? NULL : &d->rooms[index];
}

static Vector2 centre(Rectangle r)
{
    return (Vector2){ r.x + r.width / 2.0f, r.y + r.height / 2.0f };
}

// Soit tous les ennemis, soit les autres ennemis et le joueur.
#define MAX_OBSTACLES MAX_PAR_SALLE
typedef struct {
    Rectangle corps[MAX_OBSTACLES];
    int nombre;
} Obstacles;

static Obstacles obstaclesSalle(const Room *salle, const Monster *ignorer)
{
    Obstacles obstacles = {0};
    if (!salle) return obstacles;
    for (int i = 0; i < salle->nbMonstres; i++) {
        const Monster *m = &salle->monstres[i];
        if (m != ignorer) obstacles.corps[obstacles.nombre++] = hitboxMonstre(m);
    }
    return obstacles;
}

// Sur chaque axe, garder le contact le plus proche puis glisser sur l'autre.
static Rectangle avancer(Rectangle depart, Rectangle cible, const Obstacles *obstacles,
                         const Dungeon *donjon)
{
    Rectangle position = depart;
    position.x = cible.x;
    for (int i = 0; i < obstacles->nombre; i++) {
        Rectangle r = obstacles->corps[i];
        if (CheckCollisionRecs(position, r)) {
            position.x = auContact(depart.x, position.x, depart.width, r.x, r.width);
        }
    }
    if (donjon && !piedsSurLeSol(donjon, position)) position.x = depart.x;

    position.y = cible.y;
    for (int i = 0; i < obstacles->nombre; i++) {
        Rectangle r = obstacles->corps[i];
        if (CheckCollisionRecs(position, r)) {
            position.y = auContact(depart.y, position.y, depart.height, r.y, r.height);
        }
    }
    if (donjon && !piedsSurLeSol(donjon, position)) position.y = depart.y;
    return position;
}

// Le joueur peut changer de salle, y compris pendant un long deplacement.
// Les monstres restent dans leur salle et ont donc des obstacles fixes.
// 'sol' (monstres) : verifie aussi les tuiles, pour ne pas traverser caisses et braseros.
static Rectangle limiterTrajet(Rectangle depart, Rectangle cible, Dungeon *donjon,
                               const Obstacles *fixes, const Dungeon *sol)
{
    float dx = cible.x - depart.x;
    float dy = cible.y - depart.y;
    float pasMax = fminf(TAILLE_MONSTRE, fminf(HITBOX_W, HITBOX_H));
    int nbPas = (int)ceilf(fmaxf(fabsf(dx), fabsf(dy)) / pasMax);

    Rectangle position = depart;
    for (int restants = nbPas; restants > 0; restants--) {
        Rectangle suivant = cible;
        if (restants > 1) {
            suivant.x = position.x + (cible.x - position.x) / restants;
            suivant.y = position.y + (cible.y - position.y) / restants;
        }
        if (donjon) {
            Obstacles proches = obstaclesSalle(salleDuJoueur(donjon, centre(position)), NULL);
            position = avancer(position, suivant, &proches, donjon);
        } else {
            position = avancer(position, suivant, fixes, sol);
        }
        if (position.x != suivant.x) cible.x = position.x;
        if (position.y != suivant.y) cible.y = position.y;
    }
    return position;
}

static bool peutToucherJoueur(const Monster *m, Rectangle joueur, Vector2 pieds)
{
    if (!CheckCollisionPointRec(pieds, m->interieur)) return false;
    bool dansLeDos = m->regardeAGauche ? pieds.x > m->centre.x : pieds.x < m->centre.x;
    if (dansLeDos) return false;

    // Au contact, les hitbox se frolent. Inclure la marge et les arrondis des float.
    float distanceOrigine = fmaxf(fabsf(pieds.x), fabsf(pieds.y));
    float tolerance = 2.0f * MARGE_CONTACT + FLT_EPSILON * distanceOrigine;
    Rectangle zone = hitboxMonstre(m);
    zone.x -= tolerance;
    zone.y -= tolerance;
    zone.width += 2.0f * tolerance;
    zone.height += 2.0f * tolerance;
    return CheckCollisionRecs(zone, joueur);
}

static void actualiserMonstre(Monster *m, Room *salle, const Dungeon *donjon, Player *joueur,
                             Tirs *tirs, Vector2 pieds, float dt, float cadence)
{
    Rectangle depart = hitboxMonstre(m);
    updateMonster(m, pieds, dt);
    Rectangle cible = hitboxMonstre(m);
    Obstacles obstacles = obstaclesSalle(salle, m);
    obstacles.corps[obstacles.nombre++] = joueur->rect;
    Rectangle position = limiterTrajet(depart, cible, NULL, &obstacles, donjon);

    if (position.x != cible.x || position.y != cible.y) {
        m->centre = centre(position);
        m->destination = m->centre;
    }

    bool aBouge = position.x != depart.x || position.y != depart.y;
    // Mesurer le mouvement avant une eventuelle teleportation.
    if (aBouge) pasEnnemi(&m->restePas, hypotf(position.x-depart.x, position.y-depart.y),
                          hypotf(m->centre.x-pieds.x, m->centre.y-pieds.y));
    if (m->type != SQUELETTE) {
        actualiserDistance(m, salle, tirs, joueur, pieds, aBouge, dt, cadence);
        return;
    }
    bool peutToucher = peutToucherJoueur(m, joueur->rect, pieds);
    if (animerMonstre(m, aBouge, peutToucher, dt, cadence)) {
        blesserJoueur(joueur, m->degats);
    }
}

// Zone touchee par l'epee, dans la direction choisie au debut du coup
static Rectangle hitboxAttaqueJoueur(const Player *joueur)
{
    Rectangle r = joueur->rect;
    Rectangle zone;

    if (joueur->directionAttaque == VERS_HAUT || joueur->directionAttaque == VERS_BAS) {
        // Coup vertical : meme taille, tournee d'un quart de tour
        zone.width = HAUTEUR_ATTAQUE;
        zone.height = PORTEE_ATTAQUE;
        zone.x = r.x + r.width / 2.0f - zone.width / 2.0f;
        zone.y = (joueur->directionAttaque == VERS_HAUT) ? r.y - zone.height : r.y + r.height;
        return zone;
    }

    zone.width = PORTEE_ATTAQUE;
    zone.height = HAUTEUR_ATTAQUE;
    zone.y = r.y + r.height / 2.0f - zone.height / 2.0f;
    zone.x = (joueur->directionAttaque == VERS_GAUCHE) ? r.x - zone.width : r.x + r.width;
    return zone;
}

static void attaqueJoueur(Player *joueur, Room *salle)
{
    Rectangle attaque = hitboxAttaqueJoueur(joueur);

    int i = 0;

    while (i < salle->nbMonstres) {

        Monster *m = &salle->monstres[i];

        if (CheckCollisionRecs(attaque, hitboxMonstre(m))) {
            blesserMonstre(m, DEGATS_JOUEUR + bonusArme(joueur));   // + epee equipee
        }

        if (m->pv <= 0) {

            // L'effet garde sa propre position, sans conserver de pointeur.
            briserSquelette(m, joueur->regardeAGauche);
            jouerBruit(SON_MORT);
            // Remplacer le monstre mort par le dernier
            salle->monstres[i] =
                salle->monstres[salle->nbMonstres - 1];

            salle->nbMonstres--;

        } else {
            i++;
        }
    }
}

void updatePersonnages(Player *joueur, Dungeon *donjon, Tirs *tirs, float dt)
{
    avancerBris(dt);
    joueur->tempsImpact = fmaxf(0.0f, joueur->tempsImpact - dt);
    if (joueur->pv == 0) return;

    Rectangle depart = joueur->rect;
    updatePlayer(joueur, donjon);
    bool attaquait = joueur->enAttaque;
    bool impact = actualiserAttaqueJoueur(joueur, dt);
    if (!attaquait && joueur->enAttaque) jouerBruit(SON_EPEE);
    joueur->rect = limiterTrajet(depart, joueur->rect, donjon, NULL, NULL);
    pasJoueur(hypotf(joueur->rect.x-depart.x, joueur->rect.y-depart.y));
    Vector2 pieds = centre(joueur->rect);
    updateDungeon(donjon, pieds);

    // Reprendre l'adresse APRES updateDungeon, qui peut reallouer le tableau.
    Room *salle = salleDuJoueur(donjon, pieds);
    actualiserTirs(tirs, donjon, salle, joueur, centre(depart), dt);
    if (!salle || !salle->visible || joueur->pv <= 0) return;

    // Au moment de l'impact, retirer les squelettes tues avant leur tour.
    if (impact) {
        attaqueJoueur(joueur, salle);
    }

    float cadence = fminf(CADENCE_MAX, CADENCE_DEBUT + GAIN_CADENCE * palierDonjon(donjon));
    for (int i = 0; i < salle->nbMonstres && joueur->pv > 0; i++) {
        actualiserMonstre(&salle->monstres[i], salle, donjon, joueur, tirs, pieds, dt, cadence);
    }
}
