#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>
#include "raylib.h"
#include "dungeon.h"

#define IMAGE_JOUEUR   "guerrier.png"
#define TAILLE_JOUEUR  24.0f    // Largeur et hauteur du joueur en pixels
#define VITESSE_JOUEUR 200.0f   // Pixels par seconde

typedef struct {
    Rectangle rect;          // position et taille, en pixels dans le monde
    bool regardeAGauche;
    Texture2D texture;
    bool textureChargee;
    // Plus tard : int pv, pvMax, attaque, defense, ...
} Player;

void initPlayer(Player *p);                         // charge l'image
void placePlayerInRoom(Player *p, const Room *room); // met le joueur au centre d'une salle
void updatePlayer(Player *p, const Dungeon *d);     // clavier + deplacement + collisions
void drawPlayer(const Player *p);                   // a appeler entre BeginMode2D/EndMode2D
void unloadPlayer(Player *p);
Vector2 playerCenter(const Player *p);              // utile pour la camera

#endif
