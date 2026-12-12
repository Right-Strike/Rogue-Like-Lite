#ifndef DUNGEON_H
#define DUNGEON_H

#include <stdbool.h>
#include "raylib.h"

// ---- Tuiles ----
#define TILE_SIZE 32            // taille d'une tuile a l'ecran (pixels)

// ---- Taille des salles (en tuiles) ----
#define ROOM_MIN_W 19
#define ROOM_MAX_W 25
#define ROOM_MIN_H 13
#define ROOM_MAX_H 19

// ---- Grille de salles ----
// Chaque salle est centree dans une "case" de CELL_W x CELL_H tuiles.
// Plus la case est grande par rapport aux salles, plus les passages sont longs.
#define GRID_W 5
#define GRID_H 5
#define CELL_W 27
#define CELL_H 22

#define WORLD_W (GRID_W * CELL_W)   // largeur de la carte complete (tuiles)
#define WORLD_H (GRID_H * CELL_H)   // hauteur de la carte complete (tuiles)

#define MAX_ROOMS (GRID_W * GRID_H)
#define NB_ROOMS 8                  // nombre de salles par niveau

// ---- Directions ----
#define UP    0
#define DOWN  1
#define LEFT  2
#define RIGHT 3

// ---- Types de tuiles ----
typedef enum {
    TILE_EMPTY,   // en dehors des salles (noir)
    TILE_FLOOR,   // sol
    TILE_WALL     // mur
} Tile;

typedef struct {
    int x, y;            // coin haut-gauche dans la carte (en tuiles)
    int width, height;   // taille (en tuiles)
    int gridX, gridY;    // position dans la grille de salles
    bool links[4];       // passage vers la salle voisine (UP, DOWN, LEFT, RIGHT)
    bool visible;        // pour plus tard : salle decouverte par le joueur
} Room;

typedef struct {
    int map[WORLD_H][WORLD_W];       // type de chaque tuile
    int variant[WORLD_H][WORLD_W];   // texture de mur utilisee (0, 1 ou 2)
    int grid[GRID_H][GRID_W];        // numero de salle dans chaque case, -1 si vide
    Room rooms[MAX_ROOMS];
    int nbRooms;                     // la salle 0 est la salle de depart
} Dungeon;

// Toutes les images du donjon
typedef struct {
    Texture2D sol;
    Texture2D murs[3];   // face avant des murs (3 variantes)
    Texture2D haut;      // dessus des murs
} DungeonTextures;

DungeonTextures loadDungeonTextures(void);
void unloadDungeonTextures(DungeonTextures *tex);

void generateDungeon(Dungeon *d, int nbRooms);
void drawDungeon(const Dungeon *d, const DungeonTextures *tex, Camera2D camera);
bool isSolid(const Dungeon *d, int tileX, int tileY);
Vector2 roomCenter(const Room *room);

#endif
