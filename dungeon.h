#ifndef DUNGEON_H
#define DUNGEON_H

#define MAX_WIDTH 25
#define MAX_HEIGHT 20
#define TILE_SIZE 32

#define UP 0
#define DOWN 1
#define LEFT 2
#define RIGHT 3
#define NO_ENTRANCE -1

#include <stdbool.h>

typedef struct {
    int map[MAX_HEIGHT][MAX_WIDTH];

    int width;
    int height;

    int doors[4];

    bool visible;

} Room;

void generateRoom(Room *room, int entrance);
void drawRoom(Room *room);

#endif