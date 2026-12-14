#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>
#include "raylib.h"
#include "dungeon.h"

// ---- Image du joueur ----
#define IMAGE_JOUEUR    "assets/chevalier.png"   // planche de 9 images cote a cote
#define IMAGES_MARCHE_JOUEUR 8   // image 0 = repos, images 1 a 8 = marche
#define FRAME_SIZE      48       // taille d'une image dans le fichier (pixels)
#define DUREE_FRAME     0.07f    // temps d'affichage d'une image de marche (secondes)

// ---- Taille a l'ecran ----
#define TAILLE_SPRITE   48.0f    // taille du dessin du chevalier dans le monde (pixels)

// ---- Collisions ----
// La "hitbox" ne couvre que les pieds : en vue de 3/4, le haut du corps
// peut passer devant un mur sans le toucher.
#define HITBOX_W        26.0f
#define HITBOX_H        16.0f

#define VITESSE_JOUEUR  200.0f   // pixels par seconde

// ---- Inertie ----
#define ACCELERATION    9.0f     // plus grand = demarre plus sec
#define FREINAGE        6.0f     // plus grand = s'arrete plus net
#define PAS_ANIMATION   14.0f    // pixels parcourus entre deux images de marche
#define MAX_POUSSIERE   8
#define PV_MAX          100

// ---- Attaque du chevalier ----
#define IMAGE_ATTAQUE      "assets/chevalier_attaque.png"
#define DEGATS_JOUEUR      10
#define PORTEE_ATTAQUE     30.0f  // depuis le bord de la hitbox du chevalier
#define HAUTEUR_ATTAQUE    32.0f
#define COOLDOWN_ATTAQUE   0.60f  // duree minimale entre deux debuts de coup
#define DUREE_POSE_ATTAQUE 0.06f  // 6 poses, soit 0,36 seconde au total

// ---- Inventaire ----
#define TAILLE_INVENTAIRE 5      // cases utilisables avec les touches 1 a 5

typedef struct {
    int objet;               // numero dans data/objets.csv, -1 = case vide
    int quantite;            // les potions s'empilent
} CaseInventaire;

// Direction du regard et des attaques
typedef enum { VERS_DROITE, VERS_GAUCHE, VERS_HAUT, VERS_BAS } DirectionJoueur;

typedef struct {
    Vector2 position;        // pieds, en pixels dans le monde
    float age;               // secondes depuis l'apparition (disparait a 0,45 s)
} Poussiere;

typedef struct {
    Rectangle rect;          // hitbox (pieds), en pixels dans le monde
    bool regardeAGauche;     // sens du dessin (le chevalier est dessine de profil)
    DirectionJoueur direction;        // derniere direction de deplacement
    DirectionJoueur directionAttaque; // figee au debut du coup
    Vector2 vitesse;         // pixels par seconde (inertie)
    float distanceAnim;      // distance parcourue, pour faire avancer les jambes
    bool appuyait;           // une touche de deplacement etait appuyee a l'image d'avant
    Poussiere poussiere[MAX_POUSSIERE];

    Texture2D texture;
    bool textureChargee;

    // Animation
    bool enMouvement;
    int frame;               // 0 = repos, 1 a IMAGES_MARCHE_JOUEUR = marche

    int pv;
    float tempsImpact;       // bref flash a la reception d'un coup

    Texture2D textureAttaque;
    bool enAttaque;
    float tempsAttaque;      // secondes depuis le debut de l'animation
    float rechargeAttaque;   // secondes avant le prochain coup possible

    // Inventaire et equipement porte (-1 = rien)
    CaseInventaire inventaire[TAILLE_INVENTAIRE];
    int arme, bouclier, bottes;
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
