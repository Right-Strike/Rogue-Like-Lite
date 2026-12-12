#include "raylib.h"
#include "dungeon.h"
#include "player.h"

#include <stdbool.h>
#include <stdlib.h>
#include <time.h>


#define IMAGE_JOUEUR   "guerrier.png"
#define TAILLE_JOUEUR  25.0f    // Largeur et hauteur du joueur en pixels
#define VITESSE_JOUEUR 200.0f   // Pixels par seconde

// Le monde (les salles sont creees au fur et a mesure)
static Dungeon dungeon;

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

static void nouveauDonjon(Dungeon *d, Player *joueur)
{
    freeDungeon(d);                            // oublie l'ancien monde (s'il y en a un)
    initDungeon(d);
    placePlayerInRoom(joueur, &d->rooms[0]);   // salle 0 = salle de depart
}

int main(void)
{
    srand((unsigned int)time(NULL));

    InitWindow(800, 450, "Rogue Like MMO");
    ToggleBorderlessWindowed();
    SetTargetFPS(60);

    bool menuVisible = true;

    Player joueur;
    initPlayer(&joueur);
    nouveauDonjon(&dungeon, &joueur);

    Camera2D camera = {0};
    camera.zoom = 1.5f;   // 1.0 = taille normale, plus grand = plus zoome

    DungeonTextures texDonjon = loadDungeonTextures();

    while (!WindowShouldClose()) {
        // ---- Mise a jour ----
        if (menuVisible) {
            if (IsKeyPressed(KEY_ENTER)) {
                menuVisible = false;
            }
        } else {
            if (IsKeyPressed(KEY_R)) {
                nouveauDonjon(&dungeon, &joueur);
            }

            if (IsKeyPressed(KEY_F11)) {
                ToggleBorderlessWindowed();
            }

            updatePlayer(&joueur, &dungeon);

            // Cree les salles voisines de celle ou se trouvent les pieds du joueur
            Vector2 pieds = { joueur.rect.x + joueur.rect.width / 2.0f,
                              joueur.rect.y + joueur.rect.height / 2.0f };
            updateDungeon(&dungeon, pieds);
        }

        // La camera suit le joueur et le garde au centre de l'ecran
        camera.target = playerCenter(&joueur);
        camera.offset = (Vector2){ GetScreenWidth() / 2.0f,
                                   GetScreenHeight() / 2.0f };

        // ---- Affichage ----
        BeginDrawing();

        if (menuVisible) {
            ClearBackground(RAYWHITE);
            dessinerMenu();
        } else {
            ClearBackground(BLACK);

            BeginMode2D(camera);
                drawDungeon(&dungeon, &texDonjon, camera);
                drawPlayer(&joueur);
            EndMode2D();

            // Ici, plus tard : le HUD (PV, etc.), dessine sans la camera
        }

        EndDrawing();
    }

    unloadPlayer(&joueur);
    unloadDungeonTextures(&texDonjon);
    freeDungeon(&dungeon);

    CloseWindow();
    return 0;
}
