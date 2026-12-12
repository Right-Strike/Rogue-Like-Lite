#include "player.h"

#include <math.h>
#include <stdio.h>

// La planche d'attaque contient trois colonnes et deux lignes.
#define LARGEUR_POSE 96
#define HAUTEUR_POSE 64
#define LIGNE_PIEDS  55
#define NB_POSES     6
#define POSE_IMPACT  3   // quatrieme pose, numerotation a partir de 0

void resetPlayer(Player *p)
{
    p->rect = (Rectangle){ 0, 0, HITBOX_W, HITBOX_H };
    p->regardeAGauche = false;

    p->enMouvement = false;
    p->frame = 0;
    p->timerAnim = 0.0f;
    p->pv = PV_MAX;
    p->tempsImpact = 0.0f;
    p->enAttaque = false;
    p->tempsAttaque = 0.0f;
    p->rechargeAttaque = 0.0f;
}

void blesserJoueur(Player *p, int degats)
{
    if (p->pv <= 0 || degats <= 0) return;
    p->pv -= degats;
    if (p->pv < 0) p->pv = 0;
    p->tempsImpact = 0.16f;
}

void initPlayer(Player *p)
{
    resetPlayer(p);
    p->texture = LoadTexture(IMAGE_JOUEUR);
    p->textureChargee = IsTextureValid(p->texture);
    p->textureAttaque = LoadTexture(IMAGE_ATTAQUE);
    if (IsTextureValid(p->textureAttaque)) {
        SetTextureFilter(p->textureAttaque, TEXTURE_FILTER_POINT);
    } else {
        fprintf(stderr, "Impossible de charger %s depuis %s\n",
                IMAGE_ATTAQUE, GetWorkingDirectory());
    }

    if (p->textureChargee) {
        SetTextureFilter(p->texture, TEXTURE_FILTER_POINT);   // pixels nets
    } else {
        fprintf(stderr, "Impossible de charger %s depuis %s\n",
                IMAGE_JOUEUR, GetWorkingDirectory());
    }
}

void placePlayerInRoom(Player *p, const Room *room)
{
    Vector2 centre = roomCenter(room);
    p->rect.x = centre.x - p->rect.width / 2.0f;
    p->rect.y = centre.y - p->rect.height / 2.0f;
}

// Vrai si le rectangle touche un mur ou le vide
static bool collisionMur(const Dungeon *d, Rectangle position)
{
    // On ne teste que les tuiles touchees par le rectangle
    int x0 = (int)floorf(position.x / TILE_SIZE);
    int y0 = (int)floorf(position.y / TILE_SIZE);
    int x1 = (int)floorf((position.x + position.width - 0.01f) / TILE_SIZE);
    int y1 = (int)floorf((position.y + position.height - 0.01f) / TILE_SIZE);

    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            if (isSolid(d, x, y)) {
                return true;
            }
        }
    }

    return false;
}

static void deplacer(Player *p, const Dungeon *d, float dx, float dy)
{
    // Tester les axes separement permet de glisser le long d'un mur.
    if (dx != 0.0f) {
        Rectangle position = p->rect;
        position.x += dx;

        if (!collisionMur(d, position)) {
            p->rect.x = position.x;
        }
    }

    if (dy != 0.0f) {
        Rectangle position = p->rect;
        position.y += dy;

        if (!collisionMur(d, position)) {
            p->rect.y = position.y;
        }
    }
}

// Fait avancer l'animation de marche, ou revient a l'image de repos
static void animer(Player *p)
{
    if (p->enMouvement) {
        p->timerAnim += GetFrameTime();
        if (p->timerAnim >= DUREE_FRAME) {
            p->timerAnim -= DUREE_FRAME;
            p->frame = (p->frame + 1) % NB_FRAMES;
        }
    } else {
        p->frame = 0;
        p->timerAnim = 0.0f;
    }
}

void updatePlayer(Player *p, const Dungeon *d)
{
    float dx = 0.0f;
    float dy = 0.0f;

    // KEY_W/A/S/D = touches Z/Q/S/D sur un clavier AZERTY
    if (IsKeyDown(KEY_A)) dx -= 1.0f;
    if (IsKeyDown(KEY_D)) dx += 1.0f;
    if (IsKeyDown(KEY_W)) dy -= 1.0f;
    if (IsKeyDown(KEY_S)) dy += 1.0f;

    // Garder le meme cote pour le dessin et la zone de degats pendant le coup.
    if (!p->enAttaque && dx != 0.0f) {
        p->regardeAGauche = dx < 0.0f;
    }

    p->enMouvement = (dx != 0.0f || dy != 0.0f);

    float distance = VITESSE_JOUEUR * GetFrameTime();

    // En diagonale, garder la meme vitesse totale.
    if (dx != 0.0f && dy != 0.0f) {
        distance *= 0.70710678f;  // 1 / racine de 2
    }

    deplacer(p, d, dx * distance, dy * distance);
    animer(p);
}

bool actualiserAttaqueJoueur(Player *p, float dt)
{
    p->rechargeAttaque = fmaxf(0.0f, p->rechargeAttaque - dt);

    if (p->enAttaque) {
        float precedent = p->tempsAttaque;
        p->tempsAttaque += dt;
        const float impact = POSE_IMPACT * DUREE_POSE_ATTAQUE;

        // Tester le franchissement de l'instant d'impact, meme a faible FPS.
        if (precedent < impact && p->tempsAttaque >= impact) {
            if (p->tempsAttaque >= impact + DUREE_POSE_ATTAQUE) {
                p->tempsAttaque = impact;  // rendre la pose au moins une fois
            }
            return true;
        }

        if (p->tempsAttaque >= NB_POSES * DUREE_POSE_ATTAQUE) {
            p->enAttaque = false;
            p->tempsAttaque = 0.0f;
        }
    }

    // Une pression pendant la recharge est ignoree. Maintenir Espace ne repete pas le coup.
    if (!p->enAttaque && p->rechargeAttaque <= 0.000001f && IsKeyPressed(KEY_SPACE)) {
        p->enAttaque = true;
        p->tempsAttaque = 0.0f;
        p->rechargeAttaque = COOLDOWN_ATTAQUE;
    }
    return false;
}

void drawPlayer(const Player *p)
{
    float piedsX = p->rect.x + p->rect.width / 2.0f;   // milieu des pieds
    float piedsY = p->rect.y + p->rect.height;         // bas des pieds
    Color teinte = p->tempsImpact > 0.0f ? (Color){255, 104, 104, 255} : WHITE;

    // Ombre sous les pieds (donne l'impression de relief)
    DrawEllipse((int)piedsX, (int)piedsY,
                TAILLE_SPRITE * 0.3f, TAILLE_SPRITE * 0.08f,
                Fade(BLACK, 0.35f));

    if (p->enAttaque && IsTextureValid(p->textureAttaque)) {
        int pose = (int)(p->tempsAttaque / DUREE_POSE_ATTAQUE);
        if (pose >= NB_POSES) pose = NB_POSES - 1;
        Rectangle source = {
            (pose % 3) * LARGEUR_POSE, (pose / 3) * HAUTEUR_POSE,
            LARGEUR_POSE, HAUTEUR_POSE
        };
        if (p->regardeAGauche) source.width = -source.width;

        // Garder les pieds au sol et laisser de la place a la lame des deux cotes.
        float echelle = TAILLE_SPRITE / FRAME_SIZE;
        Rectangle dest = {
            piedsX - LARGEUR_POSE * echelle / 2.0f,
            piedsY - LIGNE_PIEDS * echelle,
            LARGEUR_POSE * echelle, HAUTEUR_POSE * echelle
        };
        DrawTexturePro(p->textureAttaque, source, dest, (Vector2){0, 0}, 0.0f, teinte);
    } else if (p->textureChargee) {
        // Image de l'animation de marche
        Rectangle source = {
            (float)(p->frame * FRAME_SIZE), 0, FRAME_SIZE, FRAME_SIZE
        };

        // Le dessin d'origine regarde vers la droite.
        if (p->regardeAGauche) {
            source.width = -source.width;
        }

        // Le chevalier est dessine centre sur la hitbox, les pieds en bas
        Rectangle dest = {
            piedsX - TAILLE_SPRITE / 2.0f,
            piedsY - TAILLE_SPRITE,
            TAILLE_SPRITE, TAILLE_SPRITE
        };

        DrawTexturePro(p->texture, source, dest, (Vector2){ 0, 0 }, 0.0f, teinte);
    } else {
        DrawRectangleRec(p->rect, p->tempsImpact > 0.0f ? RED : BLUE);
    }
}

void unloadPlayer(Player *p)
{
    if (IsTextureValid(p->textureAttaque)) {
        UnloadTexture(p->textureAttaque);
        p->textureAttaque = (Texture2D){0};
    }
    if (p->textureChargee) {
        UnloadTexture(p->texture);
        p->textureChargee = false;
    }
}

Vector2 playerCenter(const Player *p)
{
    // Centre du dessin (et pas seulement des pieds) pour la camera
    return (Vector2){ p->rect.x + p->rect.width / 2.0f,
                      p->rect.y + p->rect.height - TAILLE_SPRITE / 2.0f };
}

