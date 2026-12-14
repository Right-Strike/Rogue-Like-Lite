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
// Plus la case est grande par rapport aux salles, plus les couloirs sont longs.
// (entre deux salles : 12 a 18 cases a l'horizontale, 15 a 21 a la verticale)
#define CELL_W 37
#define CELL_H 34

// Portes : pas forcement au milieu des murs.
// Les portes du haut et du bas restent a 6 cases au plus du milieu de la case,
// pour que les couloirs verticaux ne croisent jamais les couloirs horizontaux.
#define DECALAGE_PORTE_V 6

// Couloirs : un simple coude pour rejoindre la porte d'en face (ou tout droit
// si elles sont alignees), et parfois un zigzag en plus.
#define CHANCE_ZIGZAG   35        // % de couloirs en zigzag
#define DECALAGE_MIN_H  5         // ampleur d'un zigzag (couloirs gauche/droite)
#define DECALAGE_MAX_H  7
#define DECALAGE_MIN_V  5         // ampleur d'un zigzag (couloirs haut/bas)
#define DECALAGE_MAX_V  6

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
    TILE_WALL,    // mur
    TILE_OBSTACLE, // sol avec une caisse, un tonneau ou un brasero (bloque le passage)
    TILE_GRILLE   // sortie fermee par une grille tant qu'il reste des monstres (voir grilles.c)
} Tile;

// ---- Decoration (voir decor.c) ----
#define MAX_DECORS 48

typedef enum {
    DECOR_TORCHE_HAUT,   // accrochee sur un mur du haut
    DECOR_TORCHE_BAS,    // posee sur un mur du bas
    DECOR_BRASERO,       // obstacle
    DECOR_TONNEAU,       // obstacle
    DECOR_CAISSE,        // obstacle
    DECOR_COFFRE         // obstacle, s'ouvre avec E quand la salle est vide (voir objets.c)
} TypeDecor;

typedef struct {
    int x, y;                // tuile dans le monde
    unsigned char type;      // un TypeDecor
    unsigned char ouvert;    // pour un coffre : 1 s'il a deja ete ouvert
} ObjetDecor;

// Objet pose par terre (sorti d'un coffre), en attente d'etre ramasse
#define MAX_BUTIN 4
typedef struct {
    float x, y;              // position au sol, en pixels dans le monde
    float age;               // secondes depuis sa sortie du coffre (saut puis chute)
    int objet;               // numero dans data/objets.csv
} ObjetSol;

typedef struct {
    int gx, gy;              // position de la case dans la grille (peut etre negative)
    int x, y;                // coin haut-gauche de la salle dans le monde (en tuiles)
    int width, height;       // taille de la salle (en tuiles)
    bool exits[4];           // sortie dans chaque direction (UP, DOWN, LEFT, RIGHT)
    int portes[4];           // milieu de chaque porte (3 cases de large), en tuiles du monde :
                             // x pour UP et DOWN, y pour LEFT et RIGHT
    bool visible;            // la salle a deja ete visitee

    // La salle possede ses squelettes. Une salle vide a un pointeur NULL.
    struct Monster *monstres;
    int nbMonstres;
    int reserve;             // emplacements deja tires pour la premiere entree

    // Grilles des sorties : fermees quand le joueur entre et qu'il reste des monstres
    bool grillesFermees;
    float grilles;           // animation : 0 = levees, 1 = baissees

    // Torches, braseros, caisses, tonneaux et coffre de la salle
    ObjetDecor decors[MAX_DECORS];
    int nbDecors;

    // Objets sortis du coffre, pas encore ramasses
    ObjetSol butin[MAX_BUTIN];
    int nbButin;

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
