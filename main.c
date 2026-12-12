#include "raylib.h"
#include "dungeon.h"
#include "monster.h"
#include "player.h"
#include "collision.h"

#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>


// Le monde (les salles sont creees au fur et a mesure)
static Dungeon dungeon;
static Tirs tirs;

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

static void dessinerVie(const Player *joueur)
{
    int largeur = GetScreenWidth() - 48;
    if (largeur > 320) largeur = 320;
    if (largeur < 1) return;
    int x = (GetScreenWidth() - largeur) / 2;
    int y = GetScreenHeight() - 54;
    int hauteur = 26;
    int remplissage = largeur * joueur->pv / PV_MAX;
    Color contour = {27, 16, 36, 255};
    Color bord = joueur->tempsImpact > 0.0f ? RED : (Color){222, 174, 98, 255};

    // Cadre a coins en escalier, fixe a l'ecran.
    DrawRectangle(x - 6, y - 4, largeur + 12, hauteur + 8, contour);
    DrawRectangle(x - 4, y - 6, largeur + 8, hauteur + 12, contour);
    DrawRectangle(x - 4, y - 2, largeur + 8, hauteur + 4, bord);
    DrawRectangle(x - 2, y - 4, largeur + 4, hauteur + 8, bord);
    DrawRectangle(x - 2, y - 2, largeur + 4, hauteur + 4, contour);
    DrawRectangle(x, y, largeur, hauteur, (Color){66, 39, 55, 255});

    if (remplissage > 0) {
        DrawRectangle(x, y, remplissage, hauteur, (Color){20, 120, 74, 255});
        DrawRectangle(x, y, remplissage, hauteur - 5, (Color){35, 185, 90, 255});
        DrawRectangle(x, y, remplissage, 3, (Color){125, 232, 123, 255});
    }

    const char *texte = TextFormat("%d / %d PV", joueur->pv, PV_MAX);
    int texteX = (GetScreenWidth() - MeasureText(texte, 20)) / 2;
    DrawText(texte, texteX + 1, y + 5, 20, contour);
    DrawText(texte, texteX, y + 3, 20, WHITE);
}

static void dessinerFinDePartie(void)
{
    int cx = GetScreenWidth() / 2;
    int cy = GetScreenHeight() / 2;
    const char *titre = "Fin de partie";
    const char *relancer = "R pour recommencer";
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.72f));
    DrawText(titre, cx - MeasureText(titre, 40) / 2, cy - 44, 40, RAYWHITE);
    DrawText(relancer, cx - MeasureText(relancer, 20) / 2, cy + 14, 20, GOLD);
}

// Les memes limites que la camera du donjon, avec une marge pour le dessin.
static void dessinerPersonnages(const Dungeon *d, const Player *joueur,
                                const TexturesMonstres *textures, Camera2D camera)
{
    Vector2 haut = GetScreenToWorld2D((Vector2){0, 0}, camera);
    Vector2 bas = GetScreenToWorld2D((Vector2){GetScreenWidth(), GetScreenHeight()}, camera);
    int gxMin = (int)floorf((haut.x - TILE_SIZE) / (CELL_W * TILE_SIZE));
    int gyMin = (int)floorf((haut.y - TILE_SIZE) / (CELL_H * TILE_SIZE));
    int gxMax = (int)floorf((bas.x + TILE_SIZE) / (CELL_W * TILE_SIZE));
    int gyMax = (int)floorf((bas.y + TILE_SIZE) / (CELL_H * TILE_SIZE));
    float piedsY = joueur->rect.y + joueur->rect.height;

    const Room *active = (tirs.indexSalle >= 0 && tirs.indexSalle < d->nbRooms)
                       ? &d->rooms[tirs.indexSalle] : NULL;
    dessinerEffetsSol(active);

    // Dessiner les monstres derriere le joueur, le joueur, puis ceux devant.
    for (int passe = 0; passe < 2; passe++) {
        if (passe == 1) drawPlayer(joueur);
        for (int gy = gyMin; gy <= gyMax; gy++) {
            for (int gx = gxMin; gx <= gxMax; gx++) {
                int index = findRoom(d, gx, gy);
                if (index < 0) continue;
                const Room *salle = &d->rooms[index];
                for (int i = 0; i < salle->nbMonstres; i++) {
                    const Monster *m = &salle->monstres[i];
                    bool devant = m->etat == MONSTRE_ATTAQUE ||
                                  m->centre.y + TAILLE_MONSTRE / 2.0f > piedsY;
                    if (devant == (passe == 1)) drawMonster(m, textures->personnages[m->type]);
                }
            }
        }
    }
    dessinerEffetsDistance(active, &tirs, textures);
}

static bool nouveauDonjon(Dungeon *d, Player *joueur)
{
    tirs = (Tirs){0};
    freeDungeon(d);                            // oublie l'ancien monde (s'il y en a un)
    initDungeon(d);
    if (d->nbRooms == 0) return false;

    resetPlayer(joueur);
    placePlayerInRoom(joueur, &d->rooms[0]);   // salle 0 = salle de depart
    return true;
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
    TexturesMonstres textures = chargerTexturesMonstres();
    bool donjonPret = nouveauDonjon(&dungeon, &joueur);

    Camera2D camera = {0};
    camera.zoom = 1.5f;   // 1.0 = taille normale, plus grand = plus zoome

    DungeonTextures texDonjon = loadDungeonTextures();

    while (donjonPret && !WindowShouldClose()) {
        // ---- Mise a jour ----
        if (menuVisible) {
            if (IsKeyPressed(KEY_ENTER)) {
                menuVisible = false;
            }
        } else {
            if (IsKeyPressed(KEY_R)) {
                donjonPret = nouveauDonjon(&dungeon, &joueur);
                if (!donjonPret) break;
            }

            if (IsKeyPressed(KEY_F11)) {
                ToggleBorderlessWindowed();
            }

            updatePersonnages(&joueur, &dungeon, &tirs, GetFrameTime());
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
                dessinerPersonnages(&dungeon, &joueur, &textures, camera);
            EndMode2D();

            if (joueur.pv == 0) dessinerFinDePartie();
            dessinerVie(&joueur);
        }

        EndDrawing();
    }

    libererTexturesMonstres(&textures);
    unloadPlayer(&joueur);
    unloadDungeonTextures(&texDonjon);
    freeDungeon(&dungeon);

    CloseWindow();
    return donjonPret ? EXIT_SUCCESS : EXIT_FAILURE;
}
