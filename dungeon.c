
#include "dungeon.h"
#include "raylib.h"
#include <stdlib.h>

// Génération d'une salle aléatoire
void generateRoom(Room *room, int entrance)
{
    // 1. Dimensions aléatoires
    room->width = 12 + rand() % 14;
    room->height = 8 + rand() % 13;

    // 2. Initialisation des portes
    for (int i = 0; i < 4; i++)
    {
        room->doors[i] = 0;
    }

    // 3. Nombre de portes aléatoire (entre 1 et 4)
    int nbDoors = 1 + rand() % 4;

    // 4. Ajouter la porte d'entrée si nécessaire
    if (entrance != NO_ENTRANCE)
    {
        room->doors[entrance] = 1;
        nbDoors--;
    }

    // 5. Ajouter les autres portes
    while (nbDoors > 0)
    {
        int direction = rand() % 4;

        if (room->doors[direction] == 0)
        {
            room->doors[direction] = 1;
            nbDoors--;
        }
    }

    // 6. Génération des murs et du sol
    for (int y = 0; y < MAX_HEIGHT; y++)
    {
        for (int x = 0; x < MAX_WIDTH; x++)
        {
            if (x < room->width && y < room->height)
            {
                if (x == 0 || x == room->width - 1 ||
                    y == 0 || y == room->height - 1)
                {
                    room->map[y][x] = 1; // Mur
                }
                else
                {
                    room->map[y][x] = 0; // Sol
                }
            }
            else
            {
                room->map[y][x] = 1;
            }
        }
    }

    // 7. Positionnement des portes
    int centerX = room->width / 2;
    int centerY = room->height / 2;

    if (room->doors[UP])
        room->map[0][centerX] = 2;

    if (room->doors[DOWN])
        room->map[room->height - 1][centerX] = 2;

    if (room->doors[LEFT])
        room->map[centerY][0] = 2;

    if (room->doors[RIGHT])
        room->map[centerY][room->width - 1] = 2;
}


// Affichage de la salle avec Raylib
void drawRoom(Room *room)
{
    for (int y = 0; y < room->height; y++)
    {
        for (int x = 0; x < room->width; x++)
        {
            Color color;

            switch (room->map[y][x])
            {
                case 0:
                    color = BEIGE;
                    break;

                case 1:
                    color = DARKGRAY;
                    break;

                case 2:
                    color = BROWN;
                    break;

                default:
                    color = BLACK;
                    break;
            }

            DrawRectangle(
                x * TILE_SIZE,
                y * TILE_SIZE,
                TILE_SIZE,
                TILE_SIZE,
                color
            );
        }
    }
}
