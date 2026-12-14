#include "decor.h"

#include <math.h>
#include <stdlib.h>

// ===========================================================================
//  Images
// ===========================================================================

static Texture2D chargerImage(const char *nom)
{
    Texture2D t = {0};
    if (FileExists(nom)) t = LoadTexture(nom);
    if (IsTextureValid(t)) SetTextureFilter(t, TEXTURE_FILTER_POINT);
    return t;
}

DecorTextures chargerDecors(void)
{
    DecorTextures t;
    t.torche  = chargerImage("assets/torche.png");
    t.brasero = chargerImage("assets/brasero.png");
    t.tonneau = chargerImage("assets/tonneau.png");
    t.caisse  = chargerImage("assets/caisse.png");
    t.coffre  = chargerImage("assets/coffre.png");

    // Halo : blanc au centre, transparent au bord (dessine en mode additif)
    Image degrade = GenImageGradientRadial(128, 128, 0.0f, WHITE, BLANK);
    t.halo = LoadTextureFromImage(degrade);
    UnloadImage(degrade);
    return t;
}

void libererDecors(DecorTextures *t)
{
    if (IsTextureValid(t->torche))  UnloadTexture(t->torche);
    if (IsTextureValid(t->brasero)) UnloadTexture(t->brasero);
    if (IsTextureValid(t->tonneau)) UnloadTexture(t->tonneau);
    if (IsTextureValid(t->caisse))  UnloadTexture(t->caisse);
    if (IsTextureValid(t->coffre))  UnloadTexture(t->coffre);
    if (IsTextureValid(t->halo))    UnloadTexture(t->halo);
    *t = (DecorTextures){0};
}

// ===========================================================================
//  Placement dans une salle
// ===========================================================================

// Tuile (x, y) du monde, qui doit etre dans la case de la salle
static unsigned char *tuile(Room *r, int x, int y)
{
    return &r->tiles[y - r->gy * CELL_H][x - r->gx * CELL_W];
}

// Vrai si (x, y) est une case de sol a l'interieur de la salle (sans les murs)
static bool interieur(const Room *r, int x, int y)
{
    return x > r->x && x < r->x + r->width - 1 &&
           y > r->y && y < r->y + r->height - 1;
}

static void ajouter(Room *r, TypeDecor type, int x, int y)
{
    if (r->nbDecors >= MAX_DECORS) return;
    r->decors[r->nbDecors].type = (unsigned char)type;
    r->decors[r->nbDecors].x = x;
    r->decors[r->nbDecors].y = y;
    r->decors[r->nbDecors].ouvert = 0;
    r->nbDecors++;
}

// Cases ou l'on ne pose jamais d'obstacle (devant les sorties et les torches)
static bool reserve[CELL_H][CELL_W];

static void reserver(const Room *r, int x, int y)
{
    int lx = x - r->gx * CELL_W, ly = y - r->gy * CELL_H;
    if (lx >= 0 && lx < CELL_W && ly >= 0 && ly < CELL_H) reserve[ly][lx] = true;
}

static bool estReserve(const Room *r, int x, int y)
{
    return reserve[y - r->gy * CELL_H][x - r->gx * CELL_W];
}

// Vrai si toutes les cases de sol de la salle se rejoignent encore
static bool salleConnexe(Room *r)
{
    static int pile[CELL_W * CELL_H][2];
    static bool vu[CELL_H][CELL_W];
    int total = 0, departX = -1, departY = -1;

    for (int y = r->y + 1; y < r->y + r->height - 1; y++) {
        for (int x = r->x + 1; x < r->x + r->width - 1; x++) {
            vu[y - r->gy * CELL_H][x - r->gx * CELL_W] = false;
            if (*tuile(r, x, y) == TILE_FLOOR) {
                total++;
                if (departX < 0) { departX = x; departY = y; }
            }
        }
    }
    if (total == 0) return true;

    int n = 0, atteintes = 0;
    pile[n][0] = departX; pile[n][1] = departY; n++;
    vu[departY - r->gy * CELL_H][departX - r->gx * CELL_W] = true;

    const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 };
    while (n > 0) {
        n--;
        int x = pile[n][0], y = pile[n][1];
        atteintes++;
        for (int k = 0; k < 4; k++) {
            int nx = x + DX[k], ny = y + DY[k];
            if (!interieur(r, nx, ny) || *tuile(r, nx, ny) != TILE_FLOOR) continue;
            bool *deja = &vu[ny - r->gy * CELL_H][nx - r->gx * CELL_W];
            if (*deja) continue;
            *deja = true;
            pile[n][0] = nx; pile[n][1] = ny; n++;
        }
    }
    return atteintes == total;
}

// Essaie de bloquer ces cases. Annule si une case est interdite
// ou si une partie de la salle devient inaccessible.
static bool essayer(Room *r, const int cases[][2], int nb)
{
    for (int i = 0; i < nb; i++) {
        int x = cases[i][0], y = cases[i][1];
        if (!interieur(r, x, y) || *tuile(r, x, y) != TILE_FLOOR || estReserve(r, x, y))
            return false;
    }
    for (int i = 0; i < nb; i++) *tuile(r, cases[i][0], cases[i][1]) = TILE_OBSTACLE;
    if (salleConnexe(r)) return true;
    for (int i = 0; i < nb; i++) *tuile(r, cases[i][0], cases[i][1]) = TILE_FLOOR;
    return false;
}

static int auHasard(int min, int max) { return min + rand() % (max - min + 1); }

// Tirage centre sur 'centre', plus souvent pres du milieu qu'au bord
static int versLeMilieu(int centre, int ecart)
{
    if (ecart < 1) return centre;
    return centre + (auHasard(-ecart, ecart) + auHasard(-ecart, ecart)) / 2;
}

// Formes des groupes : seul, en ligne, en L, en carre
typedef struct { int nb; int c[4][2]; } Forme;
static const Forme FORMES[] = {
    {1, {{0,0}}},
    {2, {{0,0},{1,0}}},
    {2, {{0,0},{0,1}}},
    {3, {{0,0},{1,0},{0,1}}},
    {3, {{0,0},{1,0},{1,1}}},
    // les suivantes seulement au centre (barricades)
    {3, {{0,0},{1,0},{2,0}}},
    {3, {{0,0},{0,1},{0,2}}},
    {4, {{0,0},{1,0},{2,0},{3,0}}},
    {4, {{0,0},{1,0},{2,0},{2,1}}},
    {4, {{0,0},{1,0},{1,1},{0,1}}},
};
#define NB_FORMES_COTES  5
#define NB_FORMES        ((int)(sizeof FORMES / sizeof FORMES[0]))

static void placerTorches(Room *r)
{
    int hautY = r->y, basY = r->y + r->height - 1;
    int compteurHaut = 0, compteurBas = 0;

    for (int x = r->x + 2; x <= r->x + r->width - 3; x++) {
        // Murs du haut : pas trop pres de la sortie du haut
        if (r->exits[UP] && abs(x - r->portes[UP]) <= 2) compteurHaut = 0;
        else if (++compteurHaut % ESPACE_TORCHES == 3) {
            ajouter(r, DECOR_TORCHE_HAUT, x, hautY);
            for (int k = -1; k <= 1; k++) reserver(r, x + k, hautY + 1);
        }
        // Murs du bas
        if (r->exits[DOWN] && abs(x - r->portes[DOWN]) <= 2) compteurBas = 0;
        else if (++compteurBas % ESPACE_TORCHES == 3) {
            ajouter(r, DECOR_TORCHE_BAS, x, basY);
            for (int k = -1; k <= 1; k++) reserver(r, x + k, basY - 1);
        }
    }
}

static void reserverSorties(Room *r)
{
    int gauche = r->x + 1, droite = r->x + r->width - 2;
    int haut = r->y + 1, bas = r->y + r->height - 2;

    for (int k = -1; k <= 1; k++) {
        for (int p = 0; p < 3; p++) {
            if (r->exits[LEFT])  reserver(r, gauche + p, r->portes[LEFT] + k);
            if (r->exits[RIGHT]) reserver(r, droite - p, r->portes[RIGHT] + k);
            if (r->exits[UP])    reserver(r, r->portes[UP] + k, haut + p);
            if (r->exits[DOWN])  reserver(r, r->portes[DOWN] + k, bas - p);
        }
    }
}

// Case au hasard a 0 ou 1 case d'un mur
static void caseSurLesCotes(const Room *r, int *x, int *y)
{
    int gauche = r->x + 1, droite = r->x + r->width - 2;
    int haut = r->y + 1, bas = r->y + r->height - 2;
    switch (rand() % 4) {
        case 0:  *x = auHasard(gauche, droite); *y = haut + rand() % 2; break;
        case 1:  *x = auHasard(gauche, droite); *y = bas - rand() % 2;  break;
        case 2:  *x = gauche + rand() % 2;      *y = auHasard(haut, bas); break;
        default: *x = droite - rand() % 2;      *y = auHasard(haut, bas); break;
    }
}

void decorerSalle(Room *r, bool depart)
{
    r->nbDecors = 0;
    r->nbButin = 0;
    for (int y = 0; y < CELL_H; y++)
        for (int x = 0; x < CELL_W; x++) reserve[y][x] = false;

    placerTorches(r);   // pas devant les portes (r->portes)
    if (depart) return;                 // salle de depart : pas d'obstacles
    reserverSorties(r);

    // ---- Braseros : 2 a 3, loin des murs et espaces entre eux ----
    int braseros[BRASEROS_MAX][2];
    int nbBraseros = 0;
    int voulus = auHasard(BRASEROS_MIN, BRASEROS_MAX);
    int centreX = r->x + r->width / 2, centreY = r->y + r->height / 2;

    for (int essai = 0; essai < 200 && nbBraseros < voulus; essai++) {
        int c[1][2] = {{ versLeMilieu(centreX, (r->width - 2) / 3),
                         versLeMilieu(centreY, (r->height - 2) / 3) }};
        int x = c[0][0], y = c[0][1];
        bool loinDesMurs = x >= r->x + 3 && x <= r->x + r->width - 4 &&
                           y >= r->y + 4 && y <= r->y + r->height - 4;   // il est grand
        bool espace = true;
        for (int i = 0; i < nbBraseros; i++)
            if (abs(x - braseros[i][0]) + abs(y - braseros[i][1]) < 5) espace = false;

        if (loinDesMurs && espace && essayer(r, c, 1)) {
            braseros[nbBraseros][0] = x; braseros[nbBraseros][1] = y; nbBraseros++;
            ajouter(r, DECOR_BRASERO, x, y);
        }
    }

    // ---- Coffre : dans une salle sur trois environ, pas trop loin du centre ----
    int coffre[2] = { -100, -100 };
    if (rand() % 100 < CHANCE_COFFRE) {
        for (int essai = 0; essai < 100; essai++) {
            int c[1][2] = {{ versLeMilieu(centreX, (r->width - 2) / 3),
                             versLeMilieu(centreY, (r->height - 2) / 3) }};
            bool espace = true;
            for (int i = 0; i < nbBraseros; i++)
                if (abs(c[0][0] - braseros[i][0]) + abs(c[0][1] - braseros[i][1]) < 3) espace = false;
            // une case libre juste en dessous, pour que l'objet puisse tomber devant
            bool devantLibre = interieur(r, c[0][0], c[0][1] + 1) &&
                               *tuile(r, c[0][0], c[0][1] + 1) == TILE_FLOOR &&
                               !estReserve(r, c[0][0], c[0][1] + 1);
            if (espace && devantLibre && essayer(r, c, 1)) {
                ajouter(r, DECOR_COFFRE, c[0][0], c[0][1]);
                reserver(r, c[0][0], c[0][1] + 1);       // garder la place devant
                coffre[0] = c[0][0]; coffre[1] = c[0][1];
                break;
            }
        }
    }

    // ---- Caisses et tonneaux : surtout sur les cotes, un peu au centre ----
    int cotes  = auHasard(GROUPES_COTES_MIN, GROUPES_COTES_MAX);
    int centre = auHasard(GROUPES_CENTRE_MIN, GROUPES_CENTRE_MAX);

    for (int essai = 0; essai < 400 && (cotes > 0 || centre > 0); essai++) {
        bool auCentre = (cotes == 0);
        int x, y;
        if (auCentre) {
            x = versLeMilieu(centreX, (r->width - 2) / 3);
            y = versLeMilieu(centreY, (r->height - 2) / 3);
        } else {
            caseSurLesCotes(r, &x, &y);
        }

        const Forme *f = &FORMES[rand() % (auCentre ? NB_FORMES : NB_FORMES_COTES)];
        int cases[4][2];
        bool tropPres = false;
        for (int i = 0; i < f->nb; i++) {
            cases[i][0] = x + f->c[i][0];
            cases[i][1] = y + f->c[i][1];
            for (int b = 0; b < nbBraseros; b++)
                if (abs(cases[i][0] - braseros[b][0]) + abs(cases[i][1] - braseros[b][1]) < 2)
                    tropPres = true;
            if (abs(cases[i][0] - coffre[0]) + abs(cases[i][1] - coffre[1]) < 3)
                tropPres = true;                         // laisser le coffre degage
        }
        if (tropPres || !essayer(r, (const int (*)[2])cases, f->nb)) continue;

        for (int i = 0; i < f->nb; i++)
            ajouter(r, rand() % 3 == 0 ? DECOR_CAISSE : DECOR_TONNEAU, cases[i][0], cases[i][1]);
        if (auCentre) centre--; else cotes--;
    }
}

// ===========================================================================
//  Dessin
// ===========================================================================

bool estObstacle(const ObjetDecor *d)
{
    return d->type == DECOR_BRASERO || d->type == DECOR_TONNEAU ||
           d->type == DECOR_CAISSE || d->type == DECOR_COFFRE;
}

float piedsDecor(const ObjetDecor *d)
{
    return (float)((d->y + 1) * TILE_SIZE);
}

// Image d'animation de la flamme, decalee pour que les feux ne bougent pas ensemble
static int imageFlamme(const ObjetDecor *d)
{
    int temps = (int)(GetTime() / 0.13);
    return (temps + d->x * 7 + d->y * 3) & 3;
}

void dessinerObstacle(const ObjetDecor *d, const DecorTextures *t)
{
    float x = (float)(d->x * TILE_SIZE), bas = piedsDecor(d);
    float milieu = x + TILE_SIZE / 2.0f;
    Color ombreObjet = (Color){ 190, 190, 200, 255 };   // dans la penombre de la salle

    DrawEllipse((int)milieu, (int)bas - 2, TILE_SIZE * 0.45f, TILE_SIZE * 0.15f, Fade(BLACK, 0.35f));

    if (d->type == DECOR_BRASERO) {
        if (IsTextureValid(t->brasero)) {
            Rectangle src = { imageFlamme(d) * 24.0f, 0, 24, 32 };
            Rectangle dst = { milieu - 24, bas - 64, 48, 64 };
            DrawTexturePro(t->brasero, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
        } else {
            DrawRectangle((int)milieu - 3, (int)bas - 40, 6, 40, BROWN);
            DrawCircleV((Vector2){ milieu, bas - 44 }, 10, ORANGE);
        }
        return;
    }

    if (d->type == DECOR_COFFRE) {
        if (IsTextureValid(t->coffre)) {
            // 2 images de 20x20 (fermé, ouvert), affichees en 40x40, posees sur la case
            Rectangle src = { d->ouvert ? 20.0f : 0.0f, 0, 20, 20 };
            Rectangle dst = { milieu - 20, bas - 40, 40, 40 };
            DrawTexturePro(t->coffre, src, dst, (Vector2){0, 0}, 0.0f, WHITE);   // bien visible
        } else {
            DrawRectangle((int)x + 3, (int)bas - 24, TILE_SIZE - 6, 22, d->ouvert ? DARKGRAY : GOLD);
        }
        return;
    }

    Texture2D img = (d->type == DECOR_TONNEAU) ? t->tonneau : t->caisse;
    if (IsTextureValid(img)) {
        Rectangle src = { 0, 0, 16, 20 };
        Rectangle dst = { x, bas - 40, 32, 40 };
        DrawTexturePro(img, src, dst, (Vector2){0, 0}, 0.0f, ombreObjet);
    } else {
        DrawRectangle((int)x + 2, (int)bas - 36, TILE_SIZE - 4, 36, BROWN);
    }
}

// Cases de grille visibles a l'ecran, avec une marge
static void casesVisibles(Camera2D camera, float marge, int *gx0, int *gy0, int *gx1, int *gy1)
{
    Vector2 a = GetScreenToWorld2D((Vector2){ 0, 0 }, camera);
    Vector2 b = GetScreenToWorld2D((Vector2){ (float)GetScreenWidth(), (float)GetScreenHeight() }, camera);
    *gx0 = (int)floorf((a.x - marge) / (CELL_W * TILE_SIZE));
    *gy0 = (int)floorf((a.y - marge) / (CELL_H * TILE_SIZE));
    *gx1 = (int)floorf((b.x + marge) / (CELL_W * TILE_SIZE));
    *gy1 = (int)floorf((b.y + marge) / (CELL_H * TILE_SIZE));
}

// Une torche murale disparait si un passage a ete creuse a sa place
static bool torcheEnPlace(const Room *r, const ObjetDecor *d)
{
    return r->tiles[d->y - r->gy * CELL_H][d->x - r->gx * CELL_W] == TILE_WALL;
}

void dessinerTorchesMurales(const Dungeon *dj, const DecorTextures *t, Camera2D camera)
{
    int gx0, gy0, gx1, gy1;
    casesVisibles(camera, 2 * TILE_SIZE, &gx0, &gy0, &gx1, &gy1);

    for (int gy = gy0; gy <= gy1; gy++) {
        for (int gx = gx0; gx <= gx1; gx++) {
            int index = findRoom(dj, gx, gy);
            if (index < 0) continue;
            const Room *r = &dj->rooms[index];

            for (int i = 0; i < r->nbDecors; i++) {
                const ObjetDecor *d = &r->decors[i];
                if (d->type != DECOR_TORCHE_HAUT && d->type != DECOR_TORCHE_BAS) continue;
                if (!torcheEnPlace(r, d)) continue;

                // Torche du haut : accrochee sur la face du mur.
                // Torche du bas : posee sur le dessus du mur (une demi-case plus haut).
                float x = (float)(d->x * TILE_SIZE);
                float y = (float)(d->y * TILE_SIZE) - (d->type == DECOR_TORCHE_BAS ? TILE_SIZE / 2.0f : 0);
                if (IsTextureValid(t->torche)) {
                    Rectangle src = { imageFlamme(d) * 16.0f, 0, 16, 16 };
                    Rectangle dst = { x, y, TILE_SIZE, TILE_SIZE };
                    DrawTexturePro(t->torche, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
                } else {
                    DrawCircleV((Vector2){ x + TILE_SIZE / 2.0f, y + 8 }, 5, ORANGE);
                }
            }
        }
    }
}

// Halo ovale, en mode additif (la lumiere s'ajoute a ce qui est dessous)
static void halo(const DecorTextures *t, Vector2 c, float rayon, Color couleur)
{
    Rectangle src = { 0, 0, (float)t->halo.width, (float)t->halo.height };
    Rectangle dst = { c.x - rayon, c.y - rayon * 0.8f, 2 * rayon, 1.6f * rayon };
    DrawTexturePro(t->halo, src, dst, (Vector2){0, 0}, 0.0f, couleur);
}

static Color couleurFeu(float force)
{
    float k = INTENSITE_LUMIERE * force;
    if (k > 2.4f) k = 2.4f;
    return (Color){ (unsigned char)(105 * k), (unsigned char)(62 * k), (unsigned char)(20 * k), 255 };
}

void dessinerLumieres(const Dungeon *dj, const DecorTextures *t, Camera2D camera, Vector2 piedsJoueur)
{
    // 1. Assombrir tout ce qui est visible
    Vector2 a = GetScreenToWorld2D((Vector2){ 0, 0 }, camera);
    Vector2 b = GetScreenToWorld2D((Vector2){ (float)GetScreenWidth(), (float)GetScreenHeight() }, camera);
    DrawRectangle((int)a.x - 2, (int)a.y - 2, (int)(b.x - a.x) + 4, (int)(b.y - a.y) + 4,
                  (Color){ 6, 8, 20, OBSCURITE });

    if (!IsTextureValid(t->halo)) return;

    // 2. Ajouter la lumiere des flammes (on prend aussi les salles juste hors de l'ecran)
    int gx0, gy0, gx1, gy1;
    casesVisibles(camera, RAYON_BRASERO, &gx0, &gy0, &gx1, &gy1);
    float temps = (float)GetTime();

    BeginBlendMode(BLEND_ADDITIVE);
    for (int gy = gy0; gy <= gy1; gy++) {
        for (int gx = gx0; gx <= gx1; gx++) {
            int index = findRoom(dj, gx, gy);
            if (index < 0) continue;
            const Room *r = &dj->rooms[index];

            for (int i = 0; i < r->nbDecors; i++) {
                const ObjetDecor *d = &r->decors[i];
                float cx = (d->x + 0.5f) * TILE_SIZE;
                float vacille = 1.0f + 0.06f * sinf(temps * 9.0f + d->x * 2.3f + d->y * 1.7f);

                if (d->type == DECOR_TORCHE_HAUT && torcheEnPlace(r, d))
                    halo(t, (Vector2){ cx, (d->y + 0.5f) * TILE_SIZE + 10 }, RAYON_TORCHE * vacille, couleurFeu(vacille));
                else if (d->type == DECOR_TORCHE_BAS && torcheEnPlace(r, d))
                    halo(t, (Vector2){ cx, d->y * TILE_SIZE - 14.0f }, RAYON_TORCHE * vacille, couleurFeu(vacille));
                else if (d->type == DECOR_BRASERO)
                    halo(t, (Vector2){ cx, (d->y + 1) * TILE_SIZE - 52.0f }, RAYON_BRASERO * vacille, couleurFeu(vacille));
            }
        }
    }

    // 3. Petite lumiere froide autour du chevalier, pour bien le voir
    halo(t, piedsJoueur, RAYON_JOUEUR, (Color){ 33, 34, 38, 255 });
    EndBlendMode();
}
