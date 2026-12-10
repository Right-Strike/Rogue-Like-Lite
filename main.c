
#include "raylib.h"
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>
#include "dungeon.h"

// Affichage du menu
void Menu(void)
{
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), WHITE);
    DrawText("Welcome to Rogue Like MMO!", 190, 200, 20, ORANGE);
    DrawText("Appuyez sur ENTREE pour jouer", 190, 250, 20, BLACK);
}

// Affichage des salles sauvegardees
void sauvegardeRoom(Room *ls, int taille)
{
    for (int i = 0; i < taille; i++)
    {
        if (ls[i].visible)
        {
            drawRoom(&ls[i]);
        }
    }
}

// Detecter les collisions entre joueur et murs
bool collisionMur(Room *room, Rectangle joueur)
{
    // Empecher de sortir des limites de la salle
    if (joueur.x < 0 || joueur.y < 0 ||
        joueur.x + joueur.width > room->width * TILE_SIZE ||
        joueur.y + joueur.height > room->height * TILE_SIZE)
    {
        return true;
    }

    for (int y = 0; y < room->height; y++)
    {
        for (int x = 0; x < room->width; x++)
        {
            if (room->map[y][x] == 1)
            {
                Rectangle mur = {
                    x * TILE_SIZE,
                    y * TILE_SIZE,
                    TILE_SIZE,
                    TILE_SIZE
                };

                if (CheckCollisionRecs(joueur, mur))
                {
                    return true;
                }
            }
        }
    }

    return false;
}

// Deplacer le joueur uniquement si possible
void deplacerJoueur(Room *room, Rectangle *joueur,
                   float dx, float dy)
{
    Rectangle nouvellePosition = *joueur;

    nouvellePosition.x += dx;
    nouvellePosition.y += dy;

    if (!collisionMur(room, nouvellePosition))
    {
        *joueur = nouvellePosition;
    }
}

int main(void)
{
    srand((unsigned int)time(NULL));

    InitWindow(800, 450, "Rogue Like MMO");
    SetTargetFPS(60);

    bool affiche = true;

    Room *saveRoom = malloc(sizeof(Room) * 100);

    if (saveRoom == NULL)
    {
        CloseWindow();
        return 1;
    }

    int taillesaveRoom = 0;

    // Creation de la salle
    Room room;
    generateRoom(&room, NO_ENTRANCE);
    room.visible = true;

    saveRoom[taillesaveRoom] = room;
    taillesaveRoom++;

    // Taille du joueur
    int tailleJoueur = 25 ;//TILE_SIZE >= 10 ? 10 : TILE_SIZE;

    // Position initiale au centre de la salle
    Rectangle joueur = {
        (room.width / 2) * TILE_SIZE +
            (TILE_SIZE - tailleJoueur) / 2,
        (room.height / 2) * TILE_SIZE +
            (TILE_SIZE - tailleJoueur) / 2,
        tailleJoueur,
        tailleJoueur
    };

    // Charger la texture une seule fois
    Texture2D textureJoueur = LoadTexture("blue.png");
    bool textureValide = IsTextureValid(textureJoueur);

    if (!textureValide)
    {
        printf("Impossible de charger blue.png\n");
    }

    while (!WindowShouldClose())
    {
        // Gestion des entrees
        if (affiche)
        {
            if (IsKeyPressed(KEY_ENTER))
            {
                affiche = false;
            }
        }
        else
        {
            // Nouvelle salle
            if (IsKeyPressed(KEY_R))
            {
                generateRoom(&room, NO_ENTRANCE);
                room.visible = true;

                // Remplacer la salle actuelle
                saveRoom[0] = room;

                // Replacer le joueur au centre
                joueur.x = (room.width / 2) * TILE_SIZE +
                           (TILE_SIZE - tailleJoueur) / 2;
                joueur.y = (room.height / 2) * TILE_SIZE +
                           (TILE_SIZE - tailleJoueur) / 2;
            }

            // Deplacements avec verification de collision
            float vitesse = 200.0f;
            float dt = GetFrameTime();

            if (IsKeyDown(KEY_D)){
                deplacerJoueur(&room, &joueur, vitesse * dt, 0);
            }

            if (IsKeyDown(KEY_A)){
                deplacerJoueur(&room, &joueur, -vitesse * dt, 0);
            }

            if (IsKeyDown(KEY_S)){
                deplacerJoueur(&room, &joueur, 0, vitesse * dt);
            }

            if (IsKeyDown(KEY_W)){
                deplacerJoueur(&room, &joueur, 0, -vitesse * dt);
            }
        }

        // Dessin de la frame
        BeginDrawing();
        ClearBackground(BLACK);

        if (affiche)
        {
            Menu();
        }
        else
        {
            sauvegardeRoom(saveRoom, taillesaveRoom);

            if (textureValide)
            {
                DrawTexturePro(
                    textureJoueur,
                    (Rectangle){
                        0, 0,
                        textureJoueur.width,
                        textureJoueur.height
                    },
                    joueur,
                    (Vector2){0, 0},
                    0.0f,
                    WHITE
                );
            }
            else
            {
                // Joueur bleu si l'image est absente
                DrawRectangleRec(joueur, BLUE);
            }
        }

        EndDrawing();
    }

    if (textureValide)
        UnloadTexture(textureJoueur);

    free(saveRoom);
    CloseWindow();

    return 0;
}
