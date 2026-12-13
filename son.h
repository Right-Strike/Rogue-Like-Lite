#ifndef SON_H
#define SON_H

#include <stdbool.h>

// Volumes de 0 a 1. Les deux enregistrements ont des niveaux differents.
#define VOLUME_EXPLORATION 0.46f
#define VOLUME_COMBAT      0.24f
#define VOLUME_EPEE        0.44f
#define VOLUME_FLECHE      0.58f
#define VOLUME_FEU         0.27f
#define VOLUME_MORT        0.53f
#define VOLUME_PAS         0.17f
#define VOLUME_PAS_ENNEMI  0.09f
#define CALME_APRES_COMBAT 3.5f
#define FONDU_COMBAT       0.55f
#define FONDU_EXPLORATION  0.90f

typedef enum {
    SON_EPEE, SON_FLECHE, SON_FEU, SON_MORT,
    PAS_1, PAS_2, PAS_3, PAS_4, NB_SONS
} Bruit;

void initialiserSon(void);
void arreterSon(void);          // fin de partie ou nouvelle partie
void libererSon(void);
void jouerBruit(Bruit id);
void pasJoueur(float trajet);
void pasEnnemi(float *reste, float trajet, float distance);
void actualiserMusique(bool attaqueEnnemie, float dt);

#endif
