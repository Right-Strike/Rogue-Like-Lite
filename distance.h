#ifndef DISTANCE_H
#define DISTANCE_H

#include "monster.h"
#include "player.h"

// Les fleches deja parties sont independantes de l'archer qui les a tirees.
#define MAX_FLECHES 16
typedef struct {
    Vector2 position;
    Vector2 direction;
    Rectangle salle;
    int degats;              // ceux de l'archer au moment du tir
} Fleche;

typedef struct {
    int indexSalle;
    int nombre;
    Fleche liste[MAX_FLECHES];
} Tirs;

void actualiserTirs(Tirs *tirs, Dungeon *d, Room *salle, Player *joueur,
                     Vector2 anciensPieds, float dt);
void actualiserDistance(Monster *m, Room *salle, Tirs *tirs, Player *joueur,
                       Vector2 pieds, bool aBouge, float dt, float cadence);
void dessinerEffetsSol(const Room *salle);
void dessinerEffetsDistance(const Room *salle, const Tirs *tirs,
                            const TexturesMonstres *textures);

#endif
