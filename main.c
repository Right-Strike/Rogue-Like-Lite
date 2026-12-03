#include "raylib.h"
#include <stdio.h>
#include <stdbool.h>

#include "dungeon.h"
#include <stdlib.h>
#include <time.h>

int main(void)
{
    // Initialisation du hasard
    srand(time(NULL));

    //variable
    bool affiche = false;

    //Texture
    Texture2D background = LoadTexture("blue.png");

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
        //if (IsKeyPressed(KEY_R))
        //{
            //generateRoom(&room, NO_ENTRANCE);

            //SetWindowSize(
                //room.width * TILE_SIZE,
                //room.height * TILE_SIZE
            //);
        //}

        if(IsKeyPressed(KEY_ENTER)){
            affiche = true;
        }

        //section de dessin
        BeginDrawing();

            //Menu jeu
        if(!affiche) {
            DrawTexturePro(background,
                (Rectangle){0, 0, background.width, background.height},
                (Rectangle){0, 0, 800, 450},
                (Vector2){0, 0},
                0,
                WHITE
            );

            DrawText("Welcome to Rogue Like MMO!", 190, 200, 20, ORANGE);
                
        }
        else{

            //generateRoom(&room, NO_ENTRANCE);

            SetWindowSize(
                room.width * TILE_SIZE,
                room.height * TILE_SIZE
            );

            ClearBackground(BLACK);

            drawRoom(&room);
        }
            
        EndDrawing();
        
    }

    // Fermetur

    while (!WindowShouldClose())
    {

        if(IsKeyPressed(KEY_ENTER)){
            affiche = true;
        }

        //section de dessin
        BeginDrawing();

            ClearBackground(BLUE);

            //Menu jeu
            if (!affiche) {
                DrawTexturePro(background,
                    (Rectangle){0, 0, background.width, background.height},
                    (Rectangle){0, 0, 800, 450},
                    (Vector2){0, 0},
                    0,
                    WHITE
                );

                DrawText("Welcome to Rogue Like MMO!", 190, 200, 20, ORANGE);
                
            }
            
        EndDrawing();


    }
    CloseWindow();

    return 0;
}
