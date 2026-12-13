#ifndef BRIS_H
#define BRIS_H

#include "monster.h"

void effacerBris(void);
void briserSquelette(const Monster *m, bool versGauche);
void avancerBris(float dt);
void dessinerBris(const TexturesMonstres *textures);

#endif
