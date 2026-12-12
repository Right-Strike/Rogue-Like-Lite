#ifndef COLLISION_H
#define COLLISION_H

#include "monster.h"
#include "player.h"

// Mettre a jour le joueur, le donjon et les monstres de la salle une fois par image.
void updatePersonnages(Player *joueur, Dungeon *donjon, float dt);

#endif
