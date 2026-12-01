#include "raylib.h"
#include "dungeon.h"
#include <stdlib.h>
#include <time.h>

int main(void)
{
    // Initialisation du hasard
    srand(time(NULL));

    // Création d'une salle
    Room room;

    generateRoom(&room, NO_ENTRANCE);

    // Initialisation de la fenêtre
    InitWindow(
        room.width * TILE_SIZE,
        room.height * TILE_SIZE,
        "Mon Roguelike"
    );

    SetTargetFPS(60);

    // Boucle principale
    while (!WindowShouldClose())
    {
        // Générer une nouvelle salle avec R
        if (IsKeyPressed(KEY_R))
        {
            generateRoom(&room, NO_ENTRANCE);

            SetWindowSize(
                room.width * TILE_SIZE,
                room.height * TILE_SIZE
            );
        }

        // Affichage
        BeginDrawing();

        ClearBackground(BLACK);

        drawRoom(&room);

        EndDrawing();
    }

    // Fermeture
    CloseWindow();

    return 0;
}
