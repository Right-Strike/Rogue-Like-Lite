#include "raylib.h"
#include "dungeon.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define IMAGE_JOUEUR   "guerrier.png"
#define TAILLE_JOUEUR  30.0f    // Largeur et hauteur du joueur en pixels
#define VITESSE_JOUEUR 200.0f   // Pixels par seconde

static void dessinerMenu(void)
{
    const char *titre = "Welcome to Rogue Like MMO!";
    const char *instruction = "Appuyez sur ENTREE pour jouer";

    int centreX = GetScreenWidth() / 2;
    int centreY = GetScreenHeight() / 2;

    DrawText(titre, centreX - MeasureText(titre, 24) / 2,
             centreY - 30, 24, ORANGE);

    DrawText(instruction, centreX - MeasureText(instruction, 18) / 2,
             centreY + 15, 18, DARKGRAY);
}

static void nouvelleSalle(Room *room, Rectangle *joueur)
{
    generateRoom(room, NO_ENTRANCE);
    room->visible = true;

    // Placer le joueur au centre de la case centrale.
    joueur->x = (room->width / 2) * TILE_SIZE
              + (TILE_SIZE - joueur->width) / 2.0f;

    joueur->y = (room->height / 2) * TILE_SIZE
              + (TILE_SIZE - joueur->height) / 2.0f;
}

static bool collisionMur(const Room *room, Rectangle position)
{
    // Bloquer aussi les déplacements qui sortent de la salle.
    if (position.x < 0 || position.y < 0 ||
        position.x + position.width > room->width * TILE_SIZE ||
        position.y + position.height > room->height * TILE_SIZE) {
        return true;
    }

    for (int y = 0; y < room->height; y++) {
        for (int x = 0; x < room->width; x++) {
            if (room->map[y][x] == 1) {
                Rectangle mur = {
                    x * TILE_SIZE, y * TILE_SIZE,
                    TILE_SIZE, TILE_SIZE
                };

                if (CheckCollisionRecs(position, mur)) {
                    return true;
                }
            }
        }
    }

    return false;
}

static void deplacerJoueur(const Room *room, Rectangle *joueur,
                           float dx, float dy)
{
    // Tester les axes séparément permet de glisser le long d'un mur.
    if (dx != 0.0f) {
        Rectangle position = *joueur;
        position.x += dx;

        if (!collisionMur(room, position)) {
            joueur->x = position.x;
        }
    }

    if (dy != 0.0f) {
        Rectangle position = *joueur;
        position.y += dy;

        if (!collisionMur(room, position)) {
            joueur->y = position.y;
        }
    }
}

int main(void)
{
    srand((unsigned int)time(NULL));

    InitWindow(800, 450, "Rogue Like MMO");
    SetTargetFPS(60);

    bool menuVisible = true;
    bool regardeAGauche = false;

    Room room;
    Rectangle joueur = {0, 0, TAILLE_JOUEUR, TAILLE_JOUEUR};
    nouvelleSalle(&room, &joueur);

    Texture2D textureJoueur = LoadTexture(IMAGE_JOUEUR);
    bool textureChargee = IsTextureValid(textureJoueur);

    if (!textureChargee) {
        fprintf(stderr, "Impossible de charger %s depuis %s\n",
                IMAGE_JOUEUR, GetWorkingDirectory());
    }

    while (!WindowShouldClose()) {
        // Entrées et déplacements
        if (menuVisible) {
            if (IsKeyPressed(KEY_ENTER)) {
                menuVisible = false;
            }
        } else {
            if (IsKeyPressed(KEY_R)) {
                nouvelleSalle(&room, &joueur);
            }

            float dx = 0.0f;
            float dy = 0.0f;

            if (IsKeyDown(KEY_A)) dx -= 1.0f;
            if (IsKeyDown(KEY_D)) dx += 1.0f;
            if (IsKeyDown(KEY_W)) dy -= 1.0f;
            if (IsKeyDown(KEY_S)) dy += 1.0f;

            if (dx < 0.0f) {
                regardeAGauche = true;
            } else if (dx > 0.0f) {
                regardeAGauche = false;
            }

            float distance = VITESSE_JOUEUR * GetFrameTime();

            // En diagonale, garder la même vitesse totale.
            if (dx != 0.0f && dy != 0.0f) {
                distance *= 0.70710678f;  // 1 / racine de 2
            }

            deplacerJoueur(&room, &joueur, dx * distance, dy * distance);
        }

        // Affichage à chaque frame
        BeginDrawing();

        if (menuVisible) {
            ClearBackground(RAYWHITE);
            dessinerMenu();
        } else {
            ClearBackground(BLACK);
            drawRoom(&room);

            if (textureChargee) {
                Rectangle source = {
                    0, 0, textureJoueur.width, textureJoueur.height
                };

                // Le dessin d'origine regarde vers la droite.
                if (regardeAGauche) {
                    source.width = -source.width;
                }

                DrawTexturePro(textureJoueur, source, joueur,
                               (Vector2){0, 0}, 0.0f, WHITE);
            } else {
                DrawRectangleRec(joueur, BLUE);
            }
        }

        EndDrawing();
    }

    if (textureChargee) {
        UnloadTexture(textureJoueur);
    }

    CloseWindow();
    return 0;
}