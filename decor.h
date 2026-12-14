#ifndef DECOR_H
#define DECOR_H

#include "dungeon.h"
#include "raylib.h"

// ---- Ambiance ----
#define OBSCURITE          70       // assombrissement de la salle : 0 = aucun, 255 = noir
#define RAYON_TORCHE       90.0f    // taille du halo d'une torche murale (pixels)
#define RAYON_BRASERO      110.0f   // taille du halo d'un brasero
#define RAYON_JOUEUR       70.0f    // petite lumiere autour du chevalier
#define INTENSITE_LUMIERE  1.0f     // force des halos (1.0 = normal)

// ---- Placement ----
#define ESPACE_TORCHES     5        // une torche murale toutes les 5 cases environ
#define BRASEROS_MIN       2
#define BRASEROS_MAX       3
#define GROUPES_COTES_MIN  3        // groupes de caisses/tonneaux contre les murs
#define GROUPES_COTES_MAX  5
#define GROUPES_CENTRE_MIN 1        // groupes au milieu de la salle
#define GROUPES_CENTRE_MAX 2
#define CHANCE_COFFRE      35       // % de salles avec un coffre (jamais la salle de depart)

// Toutes les images de la decoration
typedef struct {
    Texture2D torche;     // 4 images de 16x16 cote a cote
    Texture2D brasero;    // 4 images de 24x32 cote a cote
    Texture2D tonneau;    // 16x20
    Texture2D caisse;     // 16x20
    Texture2D coffre;     // 2 images de 20x20 : ferme, ouvert
    Texture2D halo;       // degrade rond, cree par le programme
} DecorTextures;

DecorTextures chargerDecors(void);
void libererDecors(DecorTextures *t);

// A appeler une seule fois par salle, quand ses murs et passages sont prets,
// AVANT de placer les monstres (ils evitent ainsi les obstacles).
void decorerSalle(Room *salle, bool depart);

// Pour le tri par profondeur avec le joueur et les monstres
bool estObstacle(const ObjetDecor *d);            // brasero, tonneau, caisse ou coffre
float piedsDecor(const ObjetDecor *d);            // Y du bas de l'objet, en pixels
void dessinerObstacle(const ObjetDecor *d, const DecorTextures *t);

// Ordre de dessin dans BeginMode2D :
//   drawDungeon -> dessinerLumieres -> dessinerTorchesMurales -> personnages et obstacles
void dessinerLumieres(const Dungeon *d, const DecorTextures *t, Camera2D camera, Vector2 piedsJoueur);
void dessinerTorchesMurales(const Dungeon *d, const DecorTextures *t, Camera2D camera);

#endif
