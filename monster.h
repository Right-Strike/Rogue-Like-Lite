#ifndef MONSTER_H
#define MONSTER_H

#include "dungeon.h"
#include "raylib.h"

#define IMAGE_MONSTRE      "assets/skeleton.png"
#define TAILLE_MONSTRE     21                // cote de la hitbox en pixels. 28 = dessin original, 21 = 75 %, 14 = 50 %
#define RAYON_DETECTION    (5.0f * TILE_SIZE)
#define VITESSE_PATROUILLE 60.0f             // pixels par seconde
#define VITESSE_POURSUITE  130.0f
#define DEGATS_SQUELETTE   20
#define PV_SQUELETTE 10

// Superficie du sol interieur, sans les murs. Au maximum 6 par salle.
#define SEUIL_GRANDE_SALLE 320
#define MIN_SALLE_NORMALE  2
#define MAX_SALLE_NORMALE  4
#define MIN_GRANDE_SALLE   3
#define MAX_GRANDE_SALLE   6

typedef enum {
    MONSTRE_REPOS,
    MONSTRE_MARCHE,
    MONSTRE_ATTAQUE
} EtatMonstre;

typedef struct Monster {
    int pv;
    Vector2 centre;         // en pixels dans le monde
    Vector2 destination;    // prochain point de patrouille
    Rectangle interieur;    // sol de la salle, sans les murs ni les passages
    bool regardeAGauche;
    EtatMonstre etat;
    float tempsAnimation;
    float recharge;
} Monster;

Texture2D chargerTextureMonstre(void);
void peuplerSalle(Room *salle);
void updateMonster(Monster *m, Vector2 piedsJoueur, float dt);
// Apres les collisions, renvoie vrai uniquement au moment d'un impact reussi.
bool animerMonstre(Monster *m, bool aBouge, bool peutToucher, float dt);
void drawMonster(const Monster *m, Texture2D texture);

void blesserMonstre(Monster *m, int degats);

#endif
