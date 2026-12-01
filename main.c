
#include "raylib.h"
#include <stdio.h>
#include <stdbool.h>

int main(void)
{
    InitWindow(800, 450, "raylib example - basic window");

    //variable
    bool affiche = false;

    //Texture
    Texture2D background = LoadTexture("blue.png");


    if (!IsTextureValid(background)) {
        printf("Erreur de chargement de galaxy.jpg\n");
    }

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