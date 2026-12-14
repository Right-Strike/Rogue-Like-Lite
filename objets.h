#ifndef OBJETS_H
#define OBJETS_H

#include "dungeon.h"
#include "player.h"
#include "raylib.h"

// ---- Fichier de configuration ----
#define FICHIER_OBJETS   "data/objets.csv"
#define MAX_DEFS_OBJETS  32
#define MAX_PILE         9         // potions empilees dans une meme case

typedef enum { EFFET_SOIN, EFFET_ARME, EFFET_DEFENSE, EFFET_VITESSE } EffetObjet;
typedef enum { COMMUN, RARE, TRES_RARE } Rarete;

// Une ligne de data/objets.csv
typedef struct {
    char nom[32];
    EffetObjet effet;    // soin, arme, defense ou vitesse
    int valeur;          // PV rendus, degats en plus, % de degats en moins, % de vitesse en plus
    Rarete rarete;       // chance de sortir d'un coffre
    int icone;           // numero de l'icone dans assets/objets.png
} DefObjet;

// Lit le fichier CSV. S'il manque, une liste par defaut est utilisee.
void chargerObjets(const char *chemin);
int nombreObjets(void);
const DefObjet *definitionObjet(int numero);

// Effets de l'equipement porte (utilises par player.c et collision.c)
int bonusArme(const Player *p);          // degats en plus
int reductionDegats(const Player *p);    // % de degats en moins
int bonusVitesse(const Player *p);       // % de vitesse en plus

// Une fois par image : ouvrir un coffre (E), ramasser, utiliser (1 a 5)
void actualiserObjets(Player *p, Dungeon *d, float dt);
void effacerMessagesObjets(void);        // nouvelle partie
void annoncerJoueur(const Player *p, const char *texte, Color couleur);

// Dessin
void dessinerButin(const Dungeon *d, Texture2D icones, Camera2D camera);   // dans BeginMode2D
void dessinerMessagesObjets(void);                                         // dans BeginMode2D
void dessinerInventaire(const Player *p, Texture2D icones);                // apres EndMode2D

#endif