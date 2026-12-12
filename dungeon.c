#include "dungeon.h"
#include "raylib.h"
#include <stdlib.h>
#include <string.h>

// Deplacement dans la grille pour chaque direction (UP, DOWN, LEFT, RIGHT)
static const int DIR_X[4] = { 0, 0, -1, 1 };
static const int DIR_Y[4] = { -1, 1, 0, 0 };

static int oppositeDirection(int dir)
{
    switch (dir) {
        case UP:    return DOWN;
        case DOWN:  return UP;
        case LEFT:  return RIGHT;
        default:    return LEFT;
    }
}

// Pose un mur avec une texture choisie au hasard (70 % / 15 % / 15 %)
static void setWall(Dungeon *d, int x, int y)
{
    d->map[y][x] = TILE_WALL;

    int r = rand() % 100;
    if (r < 70)      d->variant[y][x] = 0;
    else if (r < 85) d->variant[y][x] = 1;
    else             d->variant[y][x] = 2;
}

// Cree une salle dans la case (gx, gy) de la grille et renvoie son numero
static int addRoom(Dungeon *d, int gx, int gy)
{
    Room *r = &d->rooms[d->nbRooms];

    r->width  = ROOM_MIN_W + rand() % (ROOM_MAX_W - ROOM_MIN_W + 1);
    r->height = ROOM_MIN_H + rand() % (ROOM_MAX_H - ROOM_MIN_H + 1);
    r->gridX = gx;
    r->gridY = gy;

    // Salle centree dans sa case
    r->x = gx * CELL_W + (CELL_W - r->width) / 2;
    r->y = gy * CELL_H + (CELL_H - r->height) / 2;

    for (int i = 0; i < 4; i++) r->links[i] = false;
    r->visible = false;

    d->grid[gy][gx] = d->nbRooms;
    return d->nbRooms++;
}

// Relie deux salles voisines (b est dans la direction dir par rapport a a)
static void linkRooms(Dungeon *d, int a, int b, int dir)
{
    d->rooms[a].links[dir] = true;
    d->rooms[b].links[oppositeDirection(dir)] = true;
}

// Ecrit une salle dans la carte : murs sur le bord, sol a l'interieur
static void carveRoom(Dungeon *d, const Room *r)
{
    for (int y = r->y; y < r->y + r->height; y++) {
        for (int x = r->x; x < r->x + r->width; x++) {
            bool bord = (x == r->x || x == r->x + r->width - 1 ||
                         y == r->y || y == r->y + r->height - 1);
            if (bord) {
                setWall(d, x, y);
            } else {
                d->map[y][x] = TILE_FLOOR;
                d->variant[y][x] = 0;
            }
        }
    }
}

// Met un mur sur une case si ce n'est pas deja du sol
static void wallIfNotFloor(Dungeon *d, int x, int y)
{
    if (d->map[y][x] != TILE_FLOOR) setWall(d, x, y);
}

// Passage horizontal de 3 cases de haut entre une salle et sa voisine de droite
static void carvePassageRight(Dungeon *d, const Room *gauche, const Room *droite)
{
    int cy = gauche->gridY * CELL_H + CELL_H / 2;   // ligne du milieu commune
    int x0 = gauche->x + gauche->width - 1;           // mur droit de la salle de gauche
    int x1 = droite->x;                               // mur gauche de la salle de droite

    for (int x = x0; x <= x1; x++) {
        for (int k = -1; k <= 1; k++) {
            d->map[cy + k][x] = TILE_FLOOR;
            d->variant[cy + k][x] = 0;
        }
        wallIfNotFloor(d, x, cy - 2);
        wallIfNotFloor(d, x, cy + 2);
    }
}

// Passage vertical de 3 cases de large entre une salle et sa voisine du dessous
static void carvePassageDown(Dungeon *d, const Room *haut, const Room *bas)
{
    int cx = haut->gridX * CELL_W + CELL_W / 2;      // colonne du milieu commune
    int y0 = haut->y + haut->height - 1;              // mur du bas de la salle du haut
    int y1 = bas->y;                                  // mur du haut de la salle du bas

    for (int y = y0; y <= y1; y++) {
        for (int k = -1; k <= 1; k++) {
            d->map[y][cx + k] = TILE_FLOOR;
            d->variant[y][cx + k] = 0;
        }
        wallIfNotFloor(d, cx - 2, y);
        wallIfNotFloor(d, cx + 2, y);
    }
}

void generateDungeon(Dungeon *d, int nbRooms)
{
    if (nbRooms < 2) nbRooms = 2;
    if (nbRooms > MAX_ROOMS) nbRooms = MAX_ROOMS;

    // 1. Carte vide et grille vide
    memset(d->map, 0, sizeof d->map);           // 0 = TILE_EMPTY
    memset(d->variant, 0, sizeof d->variant);
    for (int gy = 0; gy < GRID_H; gy++)
        for (int gx = 0; gx < GRID_W; gx++)
            d->grid[gy][gx] = -1;
    d->nbRooms = 0;

    // 2. Salle de depart au centre de la grille
    int depart = addRoom(d, GRID_W / 2, GRID_H / 2);

    // 3. La salle 1 est forcement accrochee au depart (seul chemin possible)
    int dir = rand() % 4;
    int premiere = addRoom(d, GRID_W / 2 + DIR_X[dir], GRID_H / 2 + DIR_Y[dir]);
    linkRooms(d, depart, premiere, dir);

    // 4. Les autres salles s'accrochent a n'importe quelle salle SAUF le depart
    int essais = 0;
    while (d->nbRooms < nbRooms && essais < 10000) {
        essais++;

        int parent = 1 + rand() % (d->nbRooms - 1);
        dir = rand() % 4;

        int nx = d->rooms[parent].gridX + DIR_X[dir];
        int ny = d->rooms[parent].gridY + DIR_Y[dir];

        if (nx < 0 || ny < 0 || nx >= GRID_W || ny >= GRID_H) continue;
        if (d->grid[ny][nx] != -1) continue;

        int nouvelle = addRoom(d, nx, ny);
        linkRooms(d, parent, nouvelle, dir);
    }

    // 5. Dessiner toutes les salles dans la carte
    for (int i = 0; i < d->nbRooms; i++)
        carveRoom(d, &d->rooms[i]);

    // 6. Creuser les passages (seulement droite et bas pour ne pas les faire 2 fois)
    for (int i = 0; i < d->nbRooms; i++) {
        const Room *r = &d->rooms[i];

        if (r->links[RIGHT]) {
            const Room *voisine = &d->rooms[d->grid[r->gridY][r->gridX + 1]];
            carvePassageRight(d, r, voisine);
        }
        if (r->links[DOWN]) {
            const Room *voisine = &d->rooms[d->grid[r->gridY + 1][r->gridX]];
            carvePassageDown(d, r, voisine);
        }
    }

    d->rooms[depart].visible = true;
}

// Vrai si le joueur ne peut pas marcher sur cette tuile
bool isSolid(const Dungeon *d, int tileX, int tileY)
{
    if (tileX < 0 || tileY < 0 || tileX >= WORLD_W || tileY >= WORLD_H)
        return true;
    return d->map[tileY][tileX] != TILE_FLOOR;
}

// Centre d'une salle, en pixels dans le monde
Vector2 roomCenter(const Room *room)
{
    Vector2 c;
    c.x = (room->x + room->width / 2.0f) * TILE_SIZE;
    c.y = (room->y + room->height / 2.0f) * TILE_SIZE;
    return c;
}

DungeonTextures loadDungeonTextures(void)
{
    DungeonTextures tex;
    tex.sol     = LoadTexture("assets/sol.png");
    tex.murs[0] = LoadTexture("assets/mur0.png");
    tex.murs[1] = LoadTexture("assets/mur1.png");
    tex.murs[2] = LoadTexture("assets/mur2.png");
    tex.haut    = LoadTexture("assets/mur_haut.png");

    // Pixels nets quand on agrandit les images
    SetTextureFilter(tex.sol, TEXTURE_FILTER_POINT);
    for (int i = 0; i < 3; i++) SetTextureFilter(tex.murs[i], TEXTURE_FILTER_POINT);
    SetTextureFilter(tex.haut, TEXTURE_FILTER_POINT);

    return tex;
}

void unloadDungeonTextures(DungeonTextures *tex)
{
    UnloadTexture(tex->sol);
    for (int i = 0; i < 3; i++) UnloadTexture(tex->murs[i]);
    UnloadTexture(tex->haut);
}

// Type de la tuile, TILE_EMPTY si on sort de la carte
static int tileAt(const Dungeon *d, int x, int y)
{
    if (x < 0 || y < 0 || x >= WORLD_W || y >= WORLD_H) return TILE_EMPTY;
    return d->map[y][x];
}

// Un mur montre sa face avant si la case du dessous n'est pas un mur
static bool isWallFace(const Dungeon *d, int x, int y)
{
    return tileAt(d, x, y) == TILE_WALL && tileAt(d, x, y + 1) != TILE_WALL;
}

// Dessine une image 16x16 sur une tuile de la carte
static void drawTile(Texture2D texture, int x, int y)
{
    Rectangle source = { 0, 0, 16, 16 };
    Rectangle dest = {
        (float)(x * TILE_SIZE), (float)(y * TILE_SIZE),
        TILE_SIZE, TILE_SIZE
    };
    DrawTexturePro(texture, source, dest, (Vector2){ 0, 0 }, 0.0f, WHITE);
}

// Dessine seulement les tuiles visibles a l'ecran, en vue de 3/4 :
//  - un mur dont la case du dessous n'est pas un mur montre sa FACE (briques)
//    et on pose le DESSUS du mur sur la case juste au-dessus ;
//  - les autres murs montrent leur DESSUS ;
//  - le sol au pied d'un mur recoit une ombre.
void drawDungeon(const Dungeon *d, const DungeonTextures *tex, Camera2D camera)
{
    Vector2 hautGauche = GetScreenToWorld2D((Vector2){ 0, 0 }, camera);
    Vector2 basDroite  = GetScreenToWorld2D(
        (Vector2){ (float)GetScreenWidth(), (float)GetScreenHeight() }, camera);

    int xMin = (int)(hautGauche.x / TILE_SIZE) - 1;
    int yMin = (int)(hautGauche.y / TILE_SIZE) - 1;
    int xMax = (int)(basDroite.x / TILE_SIZE) + 1;
    int yMax = (int)(basDroite.y / TILE_SIZE) + 2;   // +2 : le dessus d'un mur deborde d'une case vers le haut

    if (xMin < 0) xMin = 0;
    if (yMin < 0) yMin = 0;
    if (xMax > WORLD_W - 1) xMax = WORLD_W - 1;
    if (yMax > WORLD_H - 1) yMax = WORLD_H - 1;

    Color ombre = Fade(BLACK, 0.35f);

    for (int y = yMin; y <= yMax; y++) {
        for (int x = xMin; x <= xMax; x++) {
            int tuile = d->map[y][x];

            if (tuile == TILE_FLOOR) {
                drawTile(tex->sol, x, y);

                // Ombre portee par le mur juste au-dessus
                if (tileAt(d, x, y - 1) == TILE_WALL) {
                    DrawRectangle(x * TILE_SIZE, y * TILE_SIZE,
                                  TILE_SIZE, TILE_SIZE / 4, ombre);
                }
            }
            else if (tuile == TILE_WALL) {
                if (isWallFace(d, x, y)) {
                    drawTile(tex->murs[d->variant[y][x]], x, y);
                } else {
                    drawTile(tex->haut, x, y);
                }

                // Dessus du mur pose sur la case au-dessus si elle est vide.
                // On le fait aussi pour les coins (voisin de gauche ou de droite
                // qui montre sa face) pour ne pas avoir de "cran".
                if (tileAt(d, x, y - 1) == TILE_EMPTY &&
                    (isWallFace(d, x, y) || isWallFace(d, x - 1, y) || isWallFace(d, x + 1, y))) {
                    drawTile(tex->haut, x, y - 1);
                }
            }
            // TILE_EMPTY : rien (fond noir)
        }
    }
}
