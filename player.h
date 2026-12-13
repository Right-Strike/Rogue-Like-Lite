#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>
#include "raylib.h"
#include "dungeon.h"

// ---- Image du joueur ----
#define IMAGE_JOUEUR    "assets/chevalier.png"   // planche de 4 images cote a cote
#define NB_FRAMES       4        // nombre d'images dans l'animation de marche
#define FRAME_SIZE      48       // taille d'une image dans le fichier (pixels)
#define DUREE_FRAME     0.12f    // temps d'affichage d'une image (secondes)

// ---- Taille a l'ecran ----
#define TAILLE_SPRITE   48.0f    // taille du dessin du chevalier dans le monde (pixels)

// ---- Collisions ----
// La "hitbox" ne couvre que les pieds : en vue de 3/4, le haut du corps
// peut passer devant un mur sans le toucher.
#define HITBOX_W        26.0f
#define HITBOX_H        16.0f

#define VITESSE_JOUEUR  200.0f   // pixels par seconde
#define PV_MAX          100

// ---- Attaque du chevalier ----
#define IMAGE_ATTAQUE      "assets/chevalier_attaque.png"
#define DEGATS_JOUEUR      10
#define PORTEE_ATTAQUE     30.0f  // depuis le bord de la hitbox du chevalier
#define HAUTEUR_ATTAQUE    32.0f
#define COOLDOWN_ATTAQUE   0.60f  // duree minimale entre deux debuts de coup
#define DUREE_POSE_ATTAQUE 0.06f  // 6 poses, soit 0,36 seconde au total

typedef struct {
    Rectangle rect;          // hitbox (pieds), en pixels dans le monde
    bool regardeAGauche;

    Texture2D texture;
    bool textureChargee;

    // Animation
    bool enMouvement;
    int frame;               // image affichee (0 a NB_FRAMES - 1)
    float timerAnim;

    int pv;
    float tempsImpact;       // bref flash a la reception d'un coup

    Texture2D textureAttaque;
    bool enAttaque;
    float tempsAttaque;      // secondes depuis le debut de l'animation
    float rechargeAttaque;   // secondes avant le prochain coup possible
} Player;

void initPlayer(Player *p);                          // charge l'image
void resetPlayer(Player *p);                         // nouvelle partie
void blesserJoueur(Player *p, int degats);
void placePlayerInRoom(Player *p, const Room *room); // met le joueur au centre d'une salle
void updatePlayer(Player *p, const Dungeon *d);      // clavier + deplacement + animation
bool actualiserAttaqueJoueur(Player *p, float dt);   // vrai une seule fois a l'impact
void drawPlayer(const Player *p);                    // a appeler entre BeginMode2D/EndMode2D
void unloadPlayer(Player *p);
Vector2 playerCenter(const Player *p);               // utile pour la camera

#endif
