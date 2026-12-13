#ifndef DUNGEON_H
#define DUNGEON_H

#include <stdbool.h>
#include "raylib.h"

// ---- Tuiles ----
#define TILE_SIZE 32            // taille d'une tuile dans le monde (pixels)

// ---- Taille des salles (en tuiles) ----
#define ROOM_MIN_W 19
#define ROOM_MAX_W 25
#define ROOM_MIN_H 13
#define ROOM_MAX_H 19

// ---- Grille infinie de salles ----
// Le monde est decoupe en "cases" de CELL_W x CELL_H tuiles.
// Chaque case contient au plus une salle, centree dedans.
// Plus la case est grande par rapport aux salles, plus les passages sont longs.
#define CELL_W 27
#define CELL_H 22

// Chance (en %) qu'une nouvelle salle ait une sortie vers une case encore vide.
// Chaque salle a quand meme toujours au moins une sortie vers l'inconnu.
#define CHANCE_SORTIE 50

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
    int gx, gy;              // position de la case dans la grille (peut etre negative)
    int x, y;                // coin haut-gauche de la salle dans le monde (en tuiles)
    int width, height;       // taille de la salle (en tuiles)
    bool exits[4];           // sortie dans chaque direction (UP, DOWN, LEFT, RIGHT)
    bool visible;            // la salle a deja ete visitee

    // La salle possede ses squelettes. Une salle vide a un pointeur NULL.
    struct Monster *monstres;
    int nbMonstres;
    int reserve;             // emplacements deja tires pour la premiere entree

    // Tuiles de TOUTE la case (salle + bouts de passages qui la traversent)
    unsigned char tiles[CELL_H][CELL_W];
    unsigned char variant[CELL_H][CELL_W];   // texture de mur (0, 1 ou 2)
} Room;

typedef struct {
    Room *rooms;             // tableau qui grandit au fur et a mesure (realloc)
    int nbRooms;             // la salle 0 est la salle de depart
    int capacity;
    int sallesExplorees;     // hors depart et sans compter les revisites

    // Table de hachage : retrouve vite la salle d'une case (gx, gy),
    // meme quand il y a des milliers de salles.
    int *table;              // numero de salle, ou -1 si la place est libre
    int tableSize;           // toujours une puissance de 2
} Dungeon;

// Toutes les images du donjon
typedef struct {
    Texture2D sol;
    Texture2D murs[3];   // face avant des murs (3 variantes)
    Texture2D haut;      // dessus des murs
} DungeonTextures;

DungeonTextures loadDungeonTextures(void);
void unloadDungeonTextures(DungeonTextures *tex);

int palierDonjon(const Dungeon *d);
void initDungeon(Dungeon *d);                         // salle de depart + sa voisine
void freeDungeon(Dungeon *d);                         // libere la memoire
void updateDungeon(Dungeon *d, Vector2 position);     // cree les salles autour du joueur
void drawDungeon(const Dungeon *d, const DungeonTextures *tex, Camera2D camera);

int findRoom(const Dungeon *d, int gx, int gy);  // indice de la case, ou -1
bool isSolid(const Dungeon *d, int tileX, int tileY);
Vector2 roomCenter(const Room *room);

#endif
