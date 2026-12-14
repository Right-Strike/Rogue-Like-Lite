#ifndef GRILLES_H
#define GRILLES_H

#include "dungeon.h"
#include "player.h"
#include "raylib.h"

// Grilles (herses) qui ferment les sorties d'une salle.
// Quand le joueur entre dans une salle ou il reste des monstres, elles tombent
// sur toutes les sorties. Elles remontent quand le dernier monstre est battu.

#define IMAGE_GRILLE       "assets/grille.png"
#define DUREE_GRILLE       0.35f   // secondes pour descendre ou remonter
#define MARGE_ENTREE       4.0f    // pixels : le joueur doit etre bien entre avant la fermeture
#define SOIN_SALLE_VIDEE   15      // PV rendus quand on bat tous les monstres d'une salle

Texture2D chargerGrille(void);

// A appeler a chaque image, apres le deplacement du joueur
void actualiserGrilles(Dungeon *d, Player *joueur, float dt);

// devant = false : grilles du haut et des cotes (avant les personnages)
// devant = true  : grilles du bas (apres les personnages, elles passent devant)
void dessinerGrilles(const Dungeon *d, Texture2D texture, Camera2D camera, bool devant);

#endif