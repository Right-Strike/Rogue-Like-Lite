#include "player.h"

#include <math.h>
#include <stdio.h>

void initPlayer(Player *p)
{
    p->rect = (Rectangle){ 0, 0, TAILLE_JOUEUR, TAILLE_JOUEUR };
    p->regardeAGauche = false;

    p->texture = LoadTexture(IMAGE_JOUEUR);
    p->textureChargee = IsTextureValid(p->texture);

    if (!p->textureChargee) {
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

void updatePlayer(Player *p, const Dungeon *d)
{
    float dx = 0.0f;
    float dy = 0.0f;

    // KEY_W/A/S/D = touches Z/Q/S/D sur un clavier AZERTY
    if (IsKeyDown(KEY_A)) dx -= 1.0f;
    if (IsKeyDown(KEY_D)) dx += 1.0f;
    if (IsKeyDown(KEY_W)) dy -= 1.0f;
    if (IsKeyDown(KEY_S)) dy += 1.0f;

    if (dx < 0.0f) {
        p->regardeAGauche = true;
    } else if (dx > 0.0f) {
        p->regardeAGauche = false;
    }

    float distance = VITESSE_JOUEUR * GetFrameTime();

    // En diagonale, garder la meme vitesse totale.
    if (dx != 0.0f && dy != 0.0f) {
        distance *= 0.70710678f;  // 1 / racine de 2
    }

    deplacer(p, d, dx * distance, dy * distance);
}

void drawPlayer(const Player *p)
{
    // Ombre sous les pieds (donne l'impression de relief)
    DrawEllipse((int)(p->rect.x + p->rect.width / 2.0f),
                (int)(p->rect.y + p->rect.height),
                p->rect.width * 0.45f, p->rect.height * 0.15f,
                Fade(BLACK, 0.35f));

    if (p->textureChargee) {
        Rectangle source = {
            0, 0, (float)p->texture.width, (float)p->texture.height
        };

        // Le dessin d'origine regarde vers la droite.
        if (p->regardeAGauche) {
            source.width = -source.width;
        }

        DrawTexturePro(p->texture, source, p->rect,
                       (Vector2){ 0, 0 }, 0.0f, WHITE);
    } else {
        DrawRectangleRec(p->rect, BLUE);
    }
}

void unloadPlayer(Player *p)
{
    if (p->textureChargee) {
        UnloadTexture(p->texture);
        p->textureChargee = false;
    }
}

Vector2 playerCenter(const Player *p)
{
    return (Vector2){ p->rect.x + p->rect.width / 2.0f,
                      p->rect.y + p->rect.height / 2.0f };
}
