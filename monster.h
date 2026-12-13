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
#define PV_SQUELETTE       10

// Archer. Distances en pixels et temps en secondes.
#define VISION_ARCHER      (9.0f * TILE_SIZE)
#define PORTEE_ARCHER      (5.0f * TILE_SIZE)
#define APPROCHE_ARCHER    95.0f
#define PREPARATION_TIR    0.48f
#define RECHARGE_TIR       1.30f
#define VITESSE_FLECHE     235.0f
#define DEGATS_FLECHE      10

// Magicien. Le centre de la zone est fixe des le debut de l'alerte.
#define PORTEE_MAGIE       (8.0f * TILE_SIZE)
#define RAYON_FEU          38.0f
#define ALERTE_FEU         1.00f
#define DUREE_FLAMMES      0.36f
#define RECHARGE_FEU       1.80f
#define DEGATS_FEU         20
#define TP_MIN_MS          3000
#define TP_MAX_MS          6000
#define DUREE_PORTAIL      0.33f

// Superficie du sol interieur, sans les murs, avant ajout du bonus.
#define SEUIL_GRANDE_SALLE 320
#define MIN_SALLE_NORMALE  2
#define MAX_SALLE_NORMALE  4
#define MIN_GRANDE_SALLE   3
#define MAX_GRANDE_SALLE   6

// Un ennemi supplementaire par palier, plus 12,5 % de cadence par palier.
#define SALLES_PAR_PALIER  3
#define PALIERS_MAX        4
#define GAIN_CADENCE       0.125f
#define MAX_BASE ((MAX_GRANDE_SALLE > MAX_SALLE_NORMALE) ? MAX_GRANDE_SALLE : MAX_SALLE_NORMALE)
#define MAX_PAR_SALLE (MAX_BASE + PALIERS_MAX)

typedef enum { SQUELETTE, ARCHER, MAGICIEN, NB_TYPES_MONSTRES } TypeMonstre;

typedef struct {
    Texture2D personnages[NB_TYPES_MONSTRES];
    Texture2D fleche;
    Texture2D feu;
} TexturesMonstres;

typedef enum {
    MONSTRE_REPOS,
    MONSTRE_MARCHE,
    MONSTRE_ATTAQUE
} EtatMonstre;

typedef struct Monster {
    TypeMonstre type;
    int pv;
    Vector2 centre;         // en pixels dans le monde
    Vector2 destination;    // prochain point de patrouille
    Rectangle interieur;    // sol de la salle, sans les murs ni les passages
    bool regardeAGauche;
    EtatMonstre etat;
    float tempsAnimation;
    float recharge;
    float restePas;        // distance avant le prochain bruit de pas

    // Etat individuel du magicien
    Vector2 cibleFeu;
    float prochainSaut;
    float portail;
    Vector2 origineSaut;
} Monster;

TexturesMonstres chargerTexturesMonstres(void);
void libererTexturesMonstres(TexturesMonstres *textures);
void animerDeplacement(Monster *m, bool aBouge, float dt);
void peuplerSalle(Room *salle);
void updateMonster(Monster *m, Vector2 piedsJoueur, float dt);
// Apres les collisions, renvoie vrai uniquement au moment d'un impact reussi.
bool animerMonstre(Monster *m, bool aBouge, bool peutToucher, float dt, float cadence);
void drawMonster(const Monster *m, Texture2D texture);

void blesserMonstre(Monster *m, int degats);

#endif
