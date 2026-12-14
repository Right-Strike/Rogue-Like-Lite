#include "raylib.h"
#include "dungeon.h"
#include "monster.h"
#include "player.h"
#include "collision.h"
#include "son.h"
#include "bris.h"
#include "decor.h"
#include "objets.h"
#include "grilles.h"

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

static void dessinerProgression(const Dungeon *d)
{
    int niveau = palierDonjon(d) + 1;
    const char *texte = TextFormat("Salles  %d    Niveau  %d", d->sallesExplorees, niveau);
    int w = MeasureText(texte, 16) + 24;
    DrawRectangle(14, 14, w, 38, Fade((Color){22,15,34,255}, 0.90f));
    DrawText(texte, 26, 22, 16, (Color){255,235,194,255});
    int largeur = (w-20)/(PALIERS_MAX+1);
    for (int i = 0; i <= PALIERS_MAX; i++)
        DrawRectangle(26 + i*largeur, 42, largeur-4, 4,
                      i < niveau ? ORANGE : (Color){83,68,95,255});
}

static bool danger(const Dungeon *d, const Player *p)
{
    // La musique change des la preparation d'un coup, meme si on l'esquive.
    if (p->tempsImpact > 0 || tirs.nombre > 0) return true;
    Vector2 pieds = {p->rect.x + p->rect.width*0.5f, p->rect.y + p->rect.height*0.5f};
    if (tirs.indexSalle < 0 || tirs.indexSalle >= d->nbRooms) return false;
    const Room *r = &d->rooms[tirs.indexSalle];
    for (int i = 0; i < r->nbMonstres; i++) {
        const Monster *m = &r->monstres[i];
        if (m->etat == MONSTRE_ATTAQUE && CheckCollisionPointRec(pieds, m->interieur))
            return true;
    }
    return false;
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

// Tout ce qui a des pieds : le joueur, les monstres et les obstacles (caisses,
// tonneaux, braseros). On les trie par la hauteur de leurs pieds pour que celui
// qui est plus bas a l'ecran passe devant (vue de 3/4).
typedef struct {
    float piedsY;
    const Monster *monstre;      // non NULL : un monstre
    const ObjetDecor *decor;     // non NULL : un obstacle
} Dessin;                        // les deux NULL : le joueur

#define MAX_DESSINS (16 * (MAX_PAR_SALLE + MAX_DECORS) + 1)
static Dessin dessins[MAX_DESSINS];

static int comparerDessins(const void *a, const void *b)
{
    float ya = ((const Dessin *)a)->piedsY, yb = ((const Dessin *)b)->piedsY;
    return (ya > yb) - (ya < yb);
}

// Les memes limites que la camera du donjon, avec une marge pour le dessin.
static void dessinerPersonnages(const Dungeon *d, const Player *joueur,
                                const TexturesMonstres *textures,
                                const DecorTextures *decors, Camera2D camera)
{
    Vector2 haut = GetScreenToWorld2D((Vector2){0, 0}, camera);
    Vector2 bas = GetScreenToWorld2D((Vector2){GetScreenWidth(), GetScreenHeight()}, camera);
    // Marge de 2 tuiles : un brasero depasse de 2 cases au-dessus de ses pieds.
    int gxMin = (int)floorf((haut.x - 2 * TILE_SIZE) / (CELL_W * TILE_SIZE));
    int gyMin = (int)floorf((haut.y - 2 * TILE_SIZE) / (CELL_H * TILE_SIZE));
    int gxMax = (int)floorf((bas.x + 2 * TILE_SIZE) / (CELL_W * TILE_SIZE));
    int gyMax = (int)floorf((bas.y + 2 * TILE_SIZE) / (CELL_H * TILE_SIZE));
    float piedsY = joueur->rect.y + joueur->rect.height;

    const Room *active = (tirs.indexSalle >= 0 && tirs.indexSalle < d->nbRooms)
                       ? &d->rooms[tirs.indexSalle] : NULL;
    dessinerEffetsSol(active);
    dessinerBris(textures);

    // 1. Faire la liste de tout ce qui doit etre trie
    int n = 0;
    dessins[n++] = (Dessin){ piedsY, NULL, NULL };
    for (int gy = gyMin; gy <= gyMax; gy++) {
        for (int gx = gxMin; gx <= gxMax; gx++) {
            int index = findRoom(d, gx, gy);
            if (index < 0) continue;
            const Room *salle = &d->rooms[index];

            for (int i = 0; i < salle->nbDecors && n < MAX_DESSINS; i++) {
                const ObjetDecor *o = &salle->decors[i];
                if (estObstacle(o)) dessins[n++] = (Dessin){ piedsDecor(o), NULL, o };
            }
            for (int i = 0; i < salle->nbMonstres && n < MAX_DESSINS; i++) {
                const Monster *m = &salle->monstres[i];
                float y = m->centre.y + TAILLE_MONSTRE / 2.0f;
                // Un monstre qui attaque reste devant le joueur, comme avant.
                if (m->etat == MONSTRE_ATTAQUE && y <= piedsY) y = piedsY + 0.5f;
                dessins[n++] = (Dessin){ y, m, NULL };
            }
        }
    }

    // 2. Trier du haut vers le bas de l'ecran, puis dessiner dans cet ordre
    qsort(dessins, n, sizeof dessins[0], comparerDessins);
    for (int i = 0; i < n; i++) {
        if (dessins[i].monstre)
            drawMonster(dessins[i].monstre, textures->personnages[dessins[i].monstre->type]);
        else if (dessins[i].decor)
            dessinerObstacle(dessins[i].decor, decors);
        else
            drawPlayer(joueur);
    }
    dessinerEffetsDistance(active, &tirs, textures);
}

static bool nouveauDonjon(Dungeon *d, Player *joueur)
{
    arreterSon();
    effacerBris();
    effacerMessagesObjets();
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
    initialiserSon();
    chargerObjets(FICHIER_OBJETS);            // data/objets.csv
    chargerStatsMonstres(FICHIER_MONSTRES);   // data/monstres.csv

    bool menuVisible = true;

    Player joueur;
    initPlayer(&joueur);
    TexturesMonstres textures = chargerTexturesMonstres();
    bool donjonPret = nouveauDonjon(&dungeon, &joueur);

    Camera2D camera = {0};
    camera.zoom = 1.5f;   // 1.0 = taille normale, plus grand = plus zoome

    DungeonTextures texDonjon = loadDungeonTextures();
    DecorTextures texDecor = chargerDecors();
    Texture2D icones = {0};
    if (FileExists("assets/objets.png")) icones = LoadTexture("assets/objets.png");
    if (IsTextureValid(icones)) SetTextureFilter(icones, TEXTURE_FILTER_POINT);
    Texture2D texGrille = chargerGrille();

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

            float dt = GetFrameTime();
            bool vivant = joueur.pv > 0;
            updatePersonnages(&joueur, &dungeon, &tirs, dt);
            actualiserObjets(&joueur, &dungeon, dt);   // coffres, ramassage, touches 1 a 5
            actualiserGrilles(&dungeon, &joueur, dt);  // portes fermees tant qu'il reste des monstres
            if (joueur.pv > 0) actualiserMusique(danger(&dungeon, &joueur), dt);
            else if (vivant) arreterSon();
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

            Vector2 piedsJoueur = { joueur.rect.x + joueur.rect.width / 2.0f,
                                    joueur.rect.y + joueur.rect.height };

            BeginMode2D(camera);
                drawDungeon(&dungeon, &texDonjon, camera);
                dessinerLumieres(&dungeon, &texDecor, camera, piedsJoueur);   // penombre + halos
                dessinerTorchesMurales(&dungeon, &texDecor, camera);
                dessinerGrilles(&dungeon, texGrille, camera, false);   // grilles du haut et des cotes
                dessinerButin(&dungeon, icones, camera);
                dessinerPersonnages(&dungeon, &joueur, &textures, &texDecor, camera);
                dessinerGrilles(&dungeon, texGrille, camera, true);    // grille du bas, devant le joueur
                dessinerMessagesObjets();
            EndMode2D();

            dessinerProgression(&dungeon);
            if (joueur.pv == 0) dessinerFinDePartie();
            dessinerVie(&joueur);
            dessinerInventaire(&joueur, icones);
        }

        EndDrawing();
    }

    libererSon();
    libererTexturesMonstres(&textures);
    unloadPlayer(&joueur);
    unloadDungeonTextures(&texDonjon);
    libererDecors(&texDecor);
    if (IsTextureValid(icones)) UnloadTexture(icones);
    if (IsTextureValid(texGrille)) UnloadTexture(texGrille);
    freeDungeon(&dungeon);

    CloseWindow();
    return donjonPret ? EXIT_SUCCESS : EXIT_FAILURE;
}
