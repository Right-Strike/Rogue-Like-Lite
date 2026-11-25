
#include "raylib.h"

int main(void)
{
    InitWindow(800, 450, "raylib example - basic window");

    while (!WindowShouldClose())
    {
        BeginDrawing();
            ClearBackground(RAYWHITE);
            DrawText("Welcome to Rogue Like MMO!", 190, 200, 20, ORANGE);
        EndDrawing();
        
    }

    CloseWindow();

    return 0;
}