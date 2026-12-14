#include "grilles.h"
#include "objets.h"
#include <math.h>

// Image assets/grille.png (58 x 60) :
//  - de face (sorties du haut et du bas) : x 0..47,  y 0..31
//  - de profil (sorties de gauche et de droite) : x 48..57, y 0..59
static const Rectangle FACE   = { 0, 0, 48, 32 };
static const Rectangle PROFIL = { 48, 0, 10, 60 };

Texture2D chargerGrille(void)
{
    Texture2D t = {0};
    if (FileExists(IMAGE_GRILLE)) t = LoadTexture(IMAGE_GRILLE);
    if (IsTextureValid(t)) SetTextureFilter(t, TEXTURE_FILTER_POINT);
    return t;
}

// Division "vers le bas", correcte aussi pour les nombres negatifs
static int divBas(int a, int b)
{
    return (a >= 0) ? a / b : -((-a + b - 1) / b);
}

// Tuile du milieu de la sortie 'dir' (les sorties font 3 cases de large)
static void milieuSortie(const Room *r, int dir, int *x, int *y)
{
    switch (dir) {
        case UP:    *x = r->portes[UP];   *y = r->y; break;
        case DOWN:  *x = r->portes[DOWN]; *y = r->y + r->height - 1; break;
        case LEFT:  *x = r->x;                *y = r->portes[LEFT]; break;
        default:    *x = r->x + r->width - 1; *y = r->portes[RIGHT]; break;
    }
}

// Remplace la tuile 'avant' par 'apres' sur les 3 cases de chaque sortie
static void changerSorties(Room *r, int avant, int apres)
{
    for (int dir = 0; dir < 4; dir++) {
        if (!r->exits[dir]) continue;
        int mx, my;
        milieuSortie(r, dir, &mx, &my);
        for (int k = -1; k <= 1; k++) {
            int x = (dir == UP || dir == DOWN) ? mx + k : mx;
            int y = (dir == UP || dir == DOWN) ? my : my + k;
            unsigned char *t = &r->tiles[y - r->gy * CELL_H][x - r->gx * CELL_W];
            if (*t == avant) *t = (unsigned char)apres;
        }
    }
}

// Vrai si les pieds sont entierement dans la salle (pas sur le seuil d'une sortie)
static bool bienEntre(const Room *r, Rectangle p)
{
    float gauche = (r->x + 1) * TILE_SIZE + MARGE_ENTREE;
    float droite = (r->x + r->width - 1) * TILE_SIZE - MARGE_ENTREE;
    float haut   = (r->y + 1) * TILE_SIZE + MARGE_ENTREE;
    float bas    = (r->y + r->height - 1) * TILE_SIZE - MARGE_ENTREE;
    return p.x >= gauche && p.x + p.width <= droite &&
           p.y >= haut && p.y + p.height <= bas;
}

void actualiserGrilles(Dungeon *d, Player *joueur, float dt)
{
    Rectangle p = joueur->rect;
    int tx = (int)floorf((p.x + p.width / 2) / TILE_SIZE);
    int ty = (int)floorf((p.y + p.height / 2) / TILE_SIZE);
    int index = findRoom(d, divBas(tx, CELL_W), divBas(ty, CELL_H));

    // 1. Fermer ou ouvrir les grilles de la salle du joueur
    if (index >= 0) {
        Room *r = &d->rooms[index];
        if (!r->grillesFermees && r->visible && r->nbMonstres > 0 && bienEntre(r, p)) {
            r->grillesFermees = true;
            changerSorties(r, TILE_FLOOR, TILE_GRILLE);    // on ne peut plus sortir
        }
        if (r->grillesFermees && r->nbMonstres == 0) {
            r->grillesFermees = false;
            changerSorties(r, TILE_GRILLE, TILE_FLOOR);    // salle videe : on peut repartir

            // Recompense : un peu de vie rendue
            if (joueur->pv > 0 && joueur->pv < PV_MAX) {
                int avant = joueur->pv;
                joueur->pv += SOIN_SALLE_VIDEE;
                if (joueur->pv > PV_MAX) joueur->pv = PV_MAX;
                annoncerJoueur(joueur, TextFormat("Salle videe ! +%d PV", joueur->pv - avant),
                               (Color){ 120, 230, 120, 255 });
            } else if (joueur->pv > 0) {
                annoncerJoueur(joueur, "Salle videe !", (Color){ 255, 220, 120, 255 });
            }
        }
    }

    // 2. Animation : les grilles descendent ou remontent doucement
    float pas = dt / DUREE_GRILLE;
    for (int i = 0; i < d->nbRooms; i++) {
        Room *r = &d->rooms[i];
        if (r->grillesFermees) r->grilles = fminf(1.0f, r->grilles + pas);
        else if (r->grilles > 0.0f) r->grilles = fmaxf(0.0f, r->grilles - pas);
    }
}

// Dessine la partie basse de l'image : la grille "sort" du haut et descend
static void dessinerMorceau(Texture2D tex, Rectangle src, float x, float haut,
                            float echelle, float g)
{
    float h = floorf(src.height * g);
    if (h < 1.0f) return;
    Rectangle s = { src.x, src.y + src.height - h, src.width, h };
    Rectangle dst = { x, haut, src.width * echelle, h * echelle };
    DrawTexturePro(tex, s, dst, (Vector2){0, 0}, 0.0f, WHITE);
}

// Si l'image manque : des barreaux simples
static void barreauxSimples(float x, float y, float w, float h, bool face)
{
    Color fer = {120, 126, 148, 255}, sombre = {28, 24, 34, 255};
    if (face) {
        for (float bx = x + 4; bx < x + w - 4; bx += 12) {
            DrawRectangle((int)bx, (int)y, 6, (int)h, sombre);
            DrawRectangle((int)bx + 1, (int)y, 4, (int)h, fer);
        }
        if (h > 10) DrawRectangle((int)x, (int)y + 6, (int)w, 5, fer);
    } else {
        DrawRectangle((int)x, (int)y, (int)w, (int)h, sombre);
        DrawRectangle((int)x + 2, (int)y, (int)w - 4, (int)h, fer);
    }
}

static void dessinerUneGrille(const Room *r, int dir, Texture2D tex, float g)
{
    int mx, my;
    milieuSortie(r, dir, &mx, &my);
    bool face = (dir == UP || dir == DOWN);

    if (face) {
        // 3 cases de large, 2 cases de haut, posee sur le bas de la tuile de sortie
        float x = (mx - 1) * TILE_SIZE;
        float haut = (my + 1) * TILE_SIZE - 2 * TILE_SIZE;
        if (IsTextureValid(tex)) dessinerMorceau(tex, FACE, x, haut, 2.0f, g);
        else barreauxSimples(x, haut, 3 * TILE_SIZE, 2 * TILE_SIZE * g, true);
    } else {
        // Vue de cote : une bande au milieu de la tuile de mur, sur les 3 cases
        float x = mx * TILE_SIZE + 6;
        float haut = (my + 2) * TILE_SIZE - 112;
        if (IsTextureValid(tex)) dessinerMorceau(tex, PROFIL, x, haut, 2.0f, g);
        else barreauxSimples(x, haut, 20, 120 * g, false);
    }
}

void dessinerGrilles(const Dungeon *d, Texture2D tex, Camera2D camera, bool devant)
{
    Vector2 a = GetScreenToWorld2D((Vector2){0, 0}, camera);
    Vector2 b = GetScreenToWorld2D((Vector2){(float)GetScreenWidth(), (float)GetScreenHeight()}, camera);
    int gxMin = (int)floorf(a.x / (CELL_W * TILE_SIZE)) - 1;
    int gyMin = (int)floorf(a.y / (CELL_H * TILE_SIZE)) - 1;
    int gxMax = (int)floorf(b.x / (CELL_W * TILE_SIZE)) + 1;
    int gyMax = (int)floorf(b.y / (CELL_H * TILE_SIZE)) + 1;

    for (int gy = gyMin; gy <= gyMax; gy++) {
        for (int gx = gxMin; gx <= gxMax; gx++) {
            int i = findRoom(d, gx, gy);
            if (i < 0) continue;
            const Room *r = &d->rooms[i];
            if (r->grilles <= 0.0f) continue;

            for (int dir = 0; dir < 4; dir++) {
                if (!r->exits[dir]) continue;
                if ((dir == DOWN) != devant) continue;
                dessinerUneGrille(r, dir, tex, r->grilles);
            }
        }
    }
}