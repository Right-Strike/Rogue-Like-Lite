#include "dungeon.h"
#include "monster.h"
#include "decor.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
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

// Division "vers le bas", correcte aussi pour les nombres negatifs
// (en C, -1 / 27 donne 0, alors qu'on veut -1)
static int floorDiv(int a, int b)
{
    return (a >= 0) ? a / b : -((-a + b - 1) / b);
}

// ---------------------------------------------------------------------------
//  Recherche des salles
// ---------------------------------------------------------------------------

// Transforme une position (gx, gy) en un nombre qui sert de place de depart
// dans la table de hachage
static unsigned int hashCell(int gx, int gy)
{
    unsigned int h = (unsigned int)gx * 73856093u ^ (unsigned int)gy * 19349663u;
    return h ^ (h >> 16);
}

// Numero de la salle dans la case (gx, gy), ou -1 s'il n'y en a pas
int findRoom(const Dungeon *d, int gx, int gy)
{
    if (d->tableSize == 0) return -1;

    unsigned int masque = (unsigned int)d->tableSize - 1;
    unsigned int pos = hashCell(gx, gy) & masque;

    // On avance jusqu'a trouver la salle ou une place libre
    while (d->table[pos] != -1) {
        const Room *r = &d->rooms[d->table[pos]];
        if (r->gx == gx && r->gy == gy) return d->table[pos];
        pos = (pos + 1) & masque;
    }
    return -1;
}

// Range la salle 'index' dans la table de hachage
static void tableInsert(Dungeon *d, int index)
{
    unsigned int masque = (unsigned int)d->tableSize - 1;
    unsigned int pos = hashCell(d->rooms[index].gx, d->rooms[index].gy) & masque;

    while (d->table[pos] != -1) pos = (pos + 1) & masque;
    d->table[pos] = index;
}

// Agrandit la table quand elle est a moitie pleine (sinon elle devient lente)
static bool tableGrow(Dungeon *d)
{
    int nouvelleTaille = (d->tableSize == 0) ? 64 : d->tableSize * 2;
    int *nouvelle = malloc(nouvelleTaille * sizeof(int));
    if (nouvelle == NULL) return false;

    for (int i = 0; i < nouvelleTaille; i++) nouvelle[i] = -1;

    free(d->table);
    d->table = nouvelle;
    d->tableSize = nouvelleTaille;

    for (int i = 0; i < d->nbRooms; i++) tableInsert(d, i);   // on re-range tout
    return true;
}

// Type de la tuile (tileX, tileY) du monde, TILE_EMPTY si aucune salle
static int tileAt(const Dungeon *d, int tileX, int tileY)
{
    int gx = floorDiv(tileX, CELL_W);
    int gy = floorDiv(tileY, CELL_H);
    int i = findRoom(d, gx, gy);
    if (i < 0) return TILE_EMPTY;

    return d->rooms[i].tiles[tileY - gy * CELL_H][tileX - gx * CELL_W];
}

static int variantAt(const Dungeon *d, int tileX, int tileY)
{
    int gx = floorDiv(tileX, CELL_W);
    int gy = floorDiv(tileY, CELL_H);
    int i = findRoom(d, gx, gy);
    if (i < 0) return 0;

    return d->rooms[i].variant[tileY - gy * CELL_H][tileX - gx * CELL_W];
}

// Change une tuile du monde (seulement si sa case contient une salle).
// Un mur recoit une texture au hasard (70 % / 15 % / 15 %).
static void setTile(Dungeon *d, int tileX, int tileY, int type)
{
    int gx = floorDiv(tileX, CELL_W);
    int gy = floorDiv(tileY, CELL_H);
    int i = findRoom(d, gx, gy);
    if (i < 0) return;

    int lx = tileX - gx * CELL_W;
    int ly = tileY - gy * CELL_H;
    Room *r = &d->rooms[i];

    r->tiles[ly][lx] = (unsigned char)type;
    r->variant[ly][lx] = 0;

    if (type == TILE_WALL) {
        int alea = rand() % 100;
        if (alea < 70)      r->variant[ly][lx] = 0;
        else if (alea < 85) r->variant[ly][lx] = 1;
        else                r->variant[ly][lx] = 2;
    }
}

// ---------------------------------------------------------------------------
//  Passages entre deux salles voisines
// ---------------------------------------------------------------------------

// Un couloir fait 3 cases de large. Il part de la porte d'une salle et arrive
// a la porte de la salle d'en face. Si les portes ne sont pas alignees, il fait
// un coude ; parfois il fait en plus un zigzag. Les virages sont toujours dans
// l'espace entre les deux salles. Les murs sont poses ensuite tout autour.
//
//   salle A ##            ##### salle B
//           ...######     ...           (exemple : un coude vers le bas)
//           .........     ...
//           ######...######..
//                ............
//
// On travaille dans un repere "le long du couloir" (a) et "en travers" (b),
// pour ecrire le meme code pour les couloirs horizontaux et verticaux.

// Sol de 3 cases de large sur un rectangle du repere (a, b)
static void creuser(Dungeon *d, bool horizontal, int a0, int a1, int b0, int b1)
{
    if (a0 > a1) { int t = a0; a0 = a1; a1 = t; }
    if (b0 > b1) { int t = b0; b0 = b1; b1 = t; }
    for (int a = a0; a <= a1; a++)
        for (int b = b0 - 1; b <= b1 + 1; b++) {
            if (horizontal) setTile(d, a, b, TILE_FLOOR);
            else            setTile(d, b, a, TILE_FLOOR);
        }
}

static int auHasard(int mini, int maxi)
{
    return (maxi <= mini) ? mini : mini + rand() % (maxi - mini + 1);
}

static int borner(int v, int mini, int maxi)
{
    return v < mini ? mini : (v > maxi ? maxi : v);
}

// debut, fin     : murs des deux salles (le long du couloir)
// depart, arrivee: milieu des deux portes (en travers)
// bMin, bMax     : le couloir reste entre ces deux lignes (ou colonnes)
static void creuserCouloir(Dungeon *d, bool horizontal, int debut, int fin,
                           int depart, int arrivee, int bMin, int bMax)
{
    int ecart = fin - debut;             // place entre les deux murs
    int decMin = horizontal ? DECALAGE_MIN_H : DECALAGE_MIN_V;
    int decMax = horizontal ? DECALAGE_MAX_H : DECALAGE_MAX_V;

    // Nombre de virages : 0 = tout droit, 1 = un coude, 2 ou 3 = zigzag
    int nb = (depart == arrivee) ? 0 : 1;
    if (rand() % 100 < CHANCE_ZIGZAG && ecart >= 12)
        nb = (ecart >= 20 && rand() % 2) ? 3 : 2;

    // Positions des virages, a 4 cases ou plus des murs des salles
    int virages[3];
    if (nb > 0) {
        int pas = (ecart - 8) / nb;
        for (int k = 0; k < nb; k++) {
            int lo = debut + 4 + k * pas;
            int hi = (k == nb - 1) ? fin - 4 : debut + 4 + (k + 1) * pas - 1;
            if (k > 0 && lo < virages[k - 1] + 6) lo = virages[k - 1] + 6;   // virages espaces
            lo = borner(lo, debut + 4, fin - 4);
            hi = borner(hi, lo, fin - 4);
            virages[k] = auHasard(lo, hi);
        }
    }

    // Niveaux successifs (en travers) : porte de depart, ..., porte d'arrivee.
    // Pour un zigzag, les niveaux du milieu partent d'un cote puis de l'autre.
    int niveaux[4];
    niveaux[0] = depart;
    int signe = (rand() % 2) ? 1 : -1;
    for (int k = 1; k < nb; k++) {
        int base = depart + (arrivee - depart) * k / nb;
        niveaux[k] = borner(base + signe * auHasard(decMin, decMax), bMin, bMax);
        signe = -signe;
    }
    niveaux[nb] = arrivee;

    // Creuser : morceaux droits + morceaux en travers aux virages
    int a = debut;
    for (int k = 0; k < nb; k++) {
        creuser(d, horizontal, a, virages[k], niveaux[k], niveaux[k]);
        creuser(d, horizontal, virages[k] - 1, virages[k] + 1, niveaux[k], niveaux[k + 1]);
        a = virages[k];
    }
    creuser(d, horizontal, a, fin, niveaux[nb], niveaux[nb]);

    // Murs : toute case vide qui touche le sol du couloir devient un mur
    for (int a2 = debut; a2 <= fin; a2++)
        for (int b = bMin - 2; b <= bMax + 2; b++) {
            int x = horizontal ? a2 : b, y = horizontal ? b : a2;
            if (tileAt(d, x, y) != TILE_EMPTY) continue;
            bool toucheSol = false;
            for (int dy = -1; dy <= 1 && !toucheSol; dy++)
                for (int dx = -1; dx <= 1; dx++)
                    if (tileAt(d, x + dx, y + dy) == TILE_FLOOR) { toucheSol = true; break; }
            if (toucheSol) setTile(d, x, y, TILE_WALL);
        }
}

// Couloir horizontal, de la salle de gauche a celle de droite.
// Il peut monter ou descendre dans toute la hauteur de la case : il est entre
// les deux salles, la ou les couloirs verticaux ne passent jamais.
static void carvePassageH(Dungeon *d, int gauche, int droite)
{
    const Room *g = &d->rooms[gauche];
    const Room *dr = &d->rooms[droite];
    int haut = g->gy * CELL_H;
    creuserCouloir(d, true, g->x + g->width - 1, dr->x,
                   g->portes[RIGHT], dr->portes[LEFT], haut + 3, haut + CELL_H - 4);
}

// Couloir vertical, de la salle du haut a celle du bas.
// Il reste sous les salles (pres du milieu de la case).
static void carvePassageV(Dungeon *d, int haut, int bas)
{
    const Room *h = &d->rooms[haut];
    const Room *b = &d->rooms[bas];
    int cx = h->gx * CELL_W + CELL_W / 2;
    creuserCouloir(d, false, h->y + h->height - 1, b->y,
                   h->portes[DOWN], b->portes[UP], cx - DECALAGE_PORTE_V, cx + DECALAGE_PORTE_V);
}

// Relie la salle a a sa voisine b, qui est dans la direction dir
static void carvePassage(Dungeon *d, int a, int b, int dir)
{
    switch (dir) {
        case RIGHT: carvePassageH(d, a, b); break;
        case LEFT:  carvePassageH(d, b, a); break;
        case DOWN:  carvePassageV(d, a, b); break;
        case UP:    carvePassageV(d, b, a); break;
    }
}

// ---------------------------------------------------------------------------
//  Creation des salles
// ---------------------------------------------------------------------------

// Cree la salle de la case (gx, gy) et renvoie son numero
static int createRoom(Dungeon *d, int gx, int gy, bool depart)
{
    // Agrandir le tableau si besoin
    if (d->nbRooms == d->capacity) {
        int nouvelleCapacite = (d->capacity == 0) ? 16 : d->capacity * 2;
        Room *nouveau = realloc(d->rooms, nouvelleCapacite * sizeof(Room));
        if (nouveau == NULL) {
            fprintf(stderr, "Plus assez de memoire pour une nouvelle salle\n");
            return -1;
        }
        d->rooms = nouveau;
        d->capacity = nouvelleCapacite;
    }

    // Agrandir la table de hachage si elle est a moitie pleine
    if ((d->nbRooms + 1) * 2 > d->tableSize) {
        if (!tableGrow(d)) {
            fprintf(stderr, "Plus assez de memoire pour une nouvelle salle\n");
            return -1;
        }
    }

    int index = d->nbRooms;
    Room *r = &d->rooms[index];

    r->gx = gx;
    r->gy = gy;
    r->width  = ROOM_MIN_W + rand() % (ROOM_MAX_W - ROOM_MIN_W + 1);
    r->height = ROOM_MIN_H + rand() % (ROOM_MAX_H - ROOM_MIN_H + 1);
    r->x = gx * CELL_W + (CELL_W - r->width) / 2;    // salle centree dans sa case
    r->y = gy * CELL_H + (CELL_H - r->height) / 2;
    r->visible = false;
    r->grillesFermees = false;
    r->grilles = 0.0f;
    memset(r->tiles, TILE_EMPTY, sizeof r->tiles);
    memset(r->variant, 0, sizeof r->variant);

    // ---- Choix des sorties ----
    if (depart) {
        // La salle de depart n'a qu'un seul chemin possible
        for (int dir = 0; dir < 4; dir++) r->exits[dir] = false;
        r->exits[rand() % 4] = true;
    } else {
        int libres[4];
        int nbLibres = 0;
        bool sortieVersInconnu = false;

        for (int dir = 0; dir < 4; dir++) {
            int voisine = findRoom(d, gx + DIR_X[dir], gy + DIR_Y[dir]);

            if (voisine >= 0) {
                // La voisine existe deja : on respecte son choix
                r->exits[dir] = d->rooms[voisine].exits[oppositeDirection(dir)];
            } else {
                // Case encore vide : sortie au hasard
                libres[nbLibres++] = dir;
                r->exits[dir] = (rand() % 100 < CHANCE_SORTIE);
                if (r->exits[dir]) sortieVersInconnu = true;
            }
        }

        // Au moins une sortie vers l'inconnu, pour que le monde continue
        if (!sortieVersInconnu && nbLibres > 0) {
            r->exits[libres[rand() % nbLibres]] = true;
        }
    }

    // ---- Position des portes (pas forcement au milieu du mur) ----
    // Une porte fait 3 cases : son milieu reste a 3 cases ou plus des coins.
    int cx = gx * CELL_W + CELL_W / 2;
    for (int dir = 0; dir < 4; dir++) {
        if (dir == LEFT || dir == RIGHT) {
            r->portes[dir] = auHasard(r->y + 3, r->y + r->height - 4);
        } else {
            int mini = r->x + 3, maxi = r->x + r->width - 4;
            if (mini < cx - DECALAGE_PORTE_V) mini = cx - DECALAGE_PORTE_V;
            if (maxi > cx + DECALAGE_PORTE_V) maxi = cx + DECALAGE_PORTE_V;
            r->portes[dir] = auHasard(mini, maxi);
        }
    }

    d->nbRooms++;
    tableInsert(d, index);

    // ---- Dessiner la salle dans ses tuiles : murs sur le bord, sol dedans ----
    for (int y = r->y; y < r->y + r->height; y++) {
        for (int x = r->x; x < r->x + r->width; x++) {
            bool bord = (x == r->x || x == r->x + r->width - 1 ||
                         y == r->y || y == r->y + r->height - 1);
            setTile(d, x, y, bord ? TILE_WALL : TILE_FLOOR);
        }
    }

    // ---- Creuser les passages vers les voisines qui existent deja ----
    for (int dir = 0; dir < 4; dir++) {
        if (!d->rooms[index].exits[dir]) continue;

        int voisine = findRoom(d, gx + DIR_X[dir], gy + DIR_Y[dir]);
        if (voisine >= 0) {
            carvePassage(d, index, voisine, dir);
        }
    }

    // Decoration AVANT les monstres : ils ne doivent pas apparaitre sur un obstacle.
    // On reprend l'adresse : les passages ont pu creer d'autres appels sur le tableau.
    r = &d->rooms[index];
    decorerSalle(r, depart);

    // Une seule fois, quand le sol, les murs et les passages sont prets.
    r->monstres = NULL;
    r->nbMonstres = 0;
    r->reserve = 0;
    if (!depart) peuplerSalle(r);

    return index;
}

// Cree les salles qui manquent derriere les sorties de la salle 'index'
static void ensureNeighbors(Dungeon *d, int index)
{
    // On recopie la position et les sorties : createRoom peut deplacer
    // le tableau en memoire (realloc), donc on ne garde pas de pointeur.
    int gx = d->rooms[index].gx;
    int gy = d->rooms[index].gy;
    bool exits[4];
    for (int dir = 0; dir < 4; dir++) exits[dir] = d->rooms[index].exits[dir];

    for (int dir = 0; dir < 4; dir++) {
        if (!exits[dir]) continue;

        int nx = gx + DIR_X[dir];
        int ny = gy + DIR_Y[dir];
        if (findRoom(d, nx, ny) < 0) {
            createRoom(d, nx, ny, false);
        }
    }
}

void initDungeon(Dungeon *d)
{
    d->sallesExplorees = 0;
    d->rooms = NULL;
    d->nbRooms = 0;
    d->capacity = 0;
    d->table = NULL;
    d->tableSize = 0;

    int depart = createRoom(d, 0, 0, true);
    if (depart < 0) return;
    d->rooms[depart].visible = true;
    ensureNeighbors(d, depart);
}

void freeDungeon(Dungeon *d)
{
    for (int i = 0; i < d->nbRooms; i++) free(d->rooms[i].monstres);
    free(d->rooms);
    free(d->table);
    d->sallesExplorees = 0;
    d->rooms = NULL;
    d->table = NULL;
    d->nbRooms = 0;
    d->capacity = 0;
    d->tableSize = 0;
}

// Valeur de 0 a PALIERS_MAX. Les trois premieres salles gardent le rythme initial.
int palierDonjon(const Dungeon *d)
{
    if (d->sallesExplorees <= 0) return 0;
    int palier = (d->sallesExplorees - 1) / SALLES_PAR_PALIER;
    return palier > PALIERS_MAX ? PALIERS_MAX : palier;
}

// A appeler a chaque image avec la position du joueur (en pixels)
void updateDungeon(Dungeon *d, Vector2 position)
{
    int tileX = (int)floorf(position.x / TILE_SIZE);
    int tileY = (int)floorf(position.y / TILE_SIZE);

    int index = findRoom(d, floorDiv(tileX, CELL_W), floorDiv(tileY, CELL_H));
    if (index < 0) return;

    // Une cellule peut contenir un couloir. Attendre que le centre des pieds
    // franchisse le seuil, meme si la salle est generee depuis longtemps.
    Room *r = &d->rooms[index];
    if (!r->visible && tileX > r->x && tileY > r->y &&
        tileX < r->x + r->width - 1 && tileY < r->y + r->height - 1 &&
        tileAt(d, tileX, tileY) == TILE_FLOOR) {
        r->visible = true;
        d->sallesExplorees++;
        int bonus = palierDonjon(d);
        r->nbMonstres += (bonus < r->reserve) ? bonus : r->reserve;
        r->reserve = 0; // plus de renforts au retour, meme si le palier change
        renforcerMonstres(r, palierDonjon(d));   // PV et degats selon le niveau
    }
    ensureNeighbors(d, index);   // les salles d'a cote existent avant qu'on les voie
}

// ---------------------------------------------------------------------------
//  Collisions et utilitaires
// ---------------------------------------------------------------------------

// Vrai si le joueur ne peut pas marcher sur cette tuile
bool isSolid(const Dungeon *d, int tileX, int tileY)
{
    return tileAt(d, tileX, tileY) != TILE_FLOOR;
}

// Centre d'une salle, en pixels dans le monde
Vector2 roomCenter(const Room *room)
{
    Vector2 c;
    c.x = (room->x + room->width / 2.0f) * TILE_SIZE;
    c.y = (room->y + room->height / 2.0f) * TILE_SIZE;
    return c;
}

// ---------------------------------------------------------------------------
//  Images et dessin
// ---------------------------------------------------------------------------

// Permet aussi de lancer le jeu sans les cinq textures de decor du groupe.
static Texture2D textureDonjon(const char *nom)
{
    Texture2D t = {0};
    if (FileExists(nom)) t = LoadTexture(nom);
    if (IsTextureValid(t)) SetTextureFilter(t, TEXTURE_FILTER_POINT);
    return t;
}

DungeonTextures loadDungeonTextures(void)
{
    return (DungeonTextures){
        .sol = textureDonjon("assets/sol.png"),
        .murs = {textureDonjon("assets/mur0.png"), textureDonjon("assets/mur1.png"),
                 textureDonjon("assets/mur2.png")},
        .haut = textureDonjon("assets/mur_haut.png")
    };
}

void unloadDungeonTextures(DungeonTextures *tex)
{
    if (IsTextureValid(tex->sol)) UnloadTexture(tex->sol);
    for (int i=0; i<3; i++)
        if (IsTextureValid(tex->murs[i])) UnloadTexture(tex->murs[i]);
    if (IsTextureValid(tex->haut)) UnloadTexture(tex->haut);
}

typedef enum { DALLE, BRIQUES, DESSUS } Decor;

static void decorSimple(Decor type, int x, int y)
{
    int u = x*TILE_SIZE, v = y*TILE_SIZE, t = TILE_SIZE;
    unsigned n = (unsigned)x*1597u ^ (unsigned)y*4051u;
    int k = (int)(n%9);
    DrawRectangle(u,v,t,t,(Color){27,24,44,255});
    if (type == DALLE) {
        DrawRectangle(u+1,v+1,t-1,t-1,(Color){46+k,43+k,68+k,255});
        DrawRectangle(u+2,v+1,t-3,1,(Color){71+k,64+k,91+k,255});
        DrawRectangle(u+1,v+2,1,t-3,(Color){61+k,54+k,81+k,255});
        DrawRectangle(u+4+k*2,v+7+k,4,1,(Color){72,67,92,255});
        DrawRectangle(u+9+k,v+t-6-k,2,2,(Color){42,38,61,255});
    } else if (type == DESSUS) {
        DrawRectangle(u+1,v+1,t-2,t-2,(Color){82+k,76+k,106+k,255});
        DrawRectangle(u+2,v+1,t-4,3,(Color){134,119,150,255});
        DrawRectangle(u+2,v+t-5,t-4,4,(Color){54,45,73,255});
        DrawRectangle(u+1,v+2,2,t-7,(Color){101,91,126,255});
    } else {
        for (int i=0;i<3;i++) {
            int yy = v + i*t/3;
            DrawRectangle(u+1,yy+1,t-1,t/3-1,(Color){67+k-8*i,58+k-7*i,89+k-9*i,255});
            DrawRectangle(u+2,yy+1,t-3,2,(Color){96-12*i,84-9*i,118-12*i,255});
            if (i%2) DrawRectangle(u+t/2,yy,2,t/3,(Color){38,33,56,255});
        }
    }
}

// Un mur montre sa face avant si la case du dessous n'est pas un mur
static bool isWallFace(const Dungeon *d, int x, int y)
{
    return tileAt(d, x, y) == TILE_WALL && tileAt(d, x, y + 1) != TILE_WALL;
}

// Dessine une image 16x16 sur une tuile du monde
static void drawTile(Texture2D texture, int x, int y, Decor type)
{
    if (!IsTextureValid(texture)) {
        decorSimple(type,x,y);
        return;
    }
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

    int xMin = (int)floorf(hautGauche.x / TILE_SIZE) - 1;
    int yMin = (int)floorf(hautGauche.y / TILE_SIZE) - 1;
    int xMax = (int)floorf(basDroite.x / TILE_SIZE) + 1;
    int yMax = (int)floorf(basDroite.y / TILE_SIZE) + 2;   // le dessus d'un mur deborde d'une case vers le haut

    Color ombre = Fade(BLACK, 0.35f);

    for (int y = yMin; y <= yMax; y++) {
        for (int x = xMin; x <= xMax; x++) {
            int tuile = tileAt(d, x, y);

            if (tuile == TILE_FLOOR || tuile == TILE_OBSTACLE || tuile == TILE_GRILLE) {   // sol dessous
                drawTile(tex->sol, x, y, DALLE);

                // Ombre portee par le mur juste au-dessus
                if (tileAt(d, x, y - 1) == TILE_WALL) {
                    DrawRectangle(x * TILE_SIZE, y * TILE_SIZE,
                                  TILE_SIZE, TILE_SIZE / 4, ombre);
                }
            }
            else if (tuile == TILE_WALL) {
                if (isWallFace(d, x, y)) {
                    drawTile(tex->murs[variantAt(d, x, y)], x, y, BRIQUES);
                } else {
                    drawTile(tex->haut, x, y, DESSUS);
                }

                // Dessus du mur pose sur la case au-dessus si elle est vide.
                // On le fait aussi pour les coins pour ne pas avoir de "cran".
                if (tileAt(d, x, y - 1) == TILE_EMPTY &&
                    (isWallFace(d, x, y) || isWallFace(d, x - 1, y) || isWallFace(d, x + 1, y))) {
                    drawTile(tex->haut, x, y - 1, DESSUS);
                }
            }
            // TILE_EMPTY : rien (fond noir)
        }
    }
}
