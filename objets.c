#include "objets.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ===========================================================================
//  Definitions des objets (data/objets.csv)
// ===========================================================================

static DefObjet defs[MAX_DEFS_OBJETS];
static int nbDefs = 0;

// Liste utilisee si le fichier CSV est absent ou illisible
static const DefObjet PAR_DEFAUT[] = {
    { "Potion de soin",      EFFET_SOIN,    30, COMMUN,    0 },
    { "Grande potion",       EFFET_SOIN,    60, RARE,      1 },
    { "Epee en fer",         EFFET_ARME,     5, COMMUN,    2 },
    { "Epee en or",          EFFET_ARME,    10, RARE,      3 },
    { "Epee en diamant",     EFFET_ARME,    18, TRES_RARE, 4 },
    { "Bouclier en bois",    EFFET_DEFENSE, 15, COMMUN,    5 },
    { "Bouclier en fer",     EFFET_DEFENSE, 25, RARE,      6 },
    { "Bouclier en or",      EFFET_DEFENSE, 35, RARE,      7 },
    { "Bouclier en diamant", EFFET_DEFENSE, 50, TRES_RARE, 8 },
    { "Bottes",              EFFET_VITESSE, 15, COMMUN,    9 },
};

static bool lireEffet(const char *mot, EffetObjet *effet)
{
    if (strcmp(mot, "soin") == 0)    { *effet = EFFET_SOIN;    return true; }
    if (strcmp(mot, "arme") == 0)    { *effet = EFFET_ARME;    return true; }
    if (strcmp(mot, "defense") == 0) { *effet = EFFET_DEFENSE; return true; }
    if (strcmp(mot, "vitesse") == 0) { *effet = EFFET_VITESSE; return true; }
    return false;
}

static bool lireRarete(const char *mot, Rarete *rarete)
{
    if (strcmp(mot, "commun") == 0)    { *rarete = COMMUN;    return true; }
    if (strcmp(mot, "rare") == 0)      { *rarete = RARE;      return true; }
    if (strcmp(mot, "tres_rare") == 0) { *rarete = TRES_RARE; return true; }
    return false;
}

// Format : nom;effet;valeur;rarete;icone   (1re ligne = en-tete)
void chargerObjets(const char *chemin)
{
    nbDefs = 0;
    FILE *f = fopen(chemin, "r");
    if (f != NULL) {
        char ligne[256];
        int numero = 0;
        while (fgets(ligne, sizeof ligne, f) && nbDefs < MAX_DEFS_OBJETS) {
            numero++;
            ligne[strcspn(ligne, "\r\n")] = '\0';
            if (numero == 1 || ligne[0] == '\0' || ligne[0] == '#') continue;

            DefObjet d;
            char effet[16], rarete[16];
            if (sscanf(ligne, "%31[^;];%15[^;];%d;%15[^;];%d",
                       d.nom, effet, &d.valeur, rarete, &d.icone) == 5 &&
                lireEffet(effet, &d.effet) && lireRarete(rarete, &d.rarete)) {
                defs[nbDefs++] = d;
            } else {
                fprintf(stderr, "%s, ligne %d ignoree : %s\n", chemin, numero, ligne);
            }
        }
        fclose(f);
    }

    if (nbDefs == 0) {
        fprintf(stderr, "%s introuvable ou vide : objets par defaut\n", chemin);
        nbDefs = (int)(sizeof PAR_DEFAUT / sizeof PAR_DEFAUT[0]);
        memcpy(defs, PAR_DEFAUT, sizeof PAR_DEFAUT);
    }
}

int nombreObjets(void) { return nbDefs; }

const DefObjet *definitionObjet(int numero)
{
    if (numero < 0 || numero >= nbDefs) return NULL;
    return &defs[numero];
}

static int valeurEquipee(int numero)
{
    const DefObjet *d = definitionObjet(numero);
    return d ? d->valeur : 0;
}

int bonusArme(const Player *p)       { return valeurEquipee(p->arme); }
int bonusVitesse(const Player *p)    { return valeurEquipee(p->bottes); }
int reductionDegats(const Player *p)
{
    int r = valeurEquipee(p->bouclier);
    return r > 90 ? 90 : r;
}

// Un objet au hasard. Plus on avance dans le donjon, plus les objets rares sortent.
// Chances (commun / rare / tres rare) : 70/25/5 % au niveau 1, 45/35/20 % au
// niveau 6, 20/45/35 % au niveau 11.
static int tirerObjet(int palier)
{
    int poids[3] = { 70 - 5 * palier, 25 + 2 * palier, 5 + 3 * palier };
    int tirage = rand() % (poids[0] + poids[1] + poids[2]);
    Rarete voulue = (tirage < poids[0]) ? COMMUN : (tirage < poids[0] + poids[1]) ? RARE : TRES_RARE;

    int candidats[MAX_DEFS_OBJETS], n = 0;
    for (int i = 0; i < nbDefs; i++)
        if (defs[i].rarete == voulue) candidats[n++] = i;
    if (n == 0) return rand() % nbDefs;       // aucune de cette rarete dans le CSV
    return candidats[rand() % n];
}

// ===========================================================================
//  Messages qui flottent au-dessus du chevalier
// ===========================================================================

#define MAX_MESSAGES 6
#define DUREE_MESSAGE 1.4f

typedef struct {
    char texte[48];
    Vector2 position;
    float age;
    Color couleur;
} Message;

static Message messages[MAX_MESSAGES];
static int nbMessages = 0;

// Indication affichee une seule image ("E : ouvrir")
static char indice[48];
static Vector2 positionIndice;

static void annoncer(const char *texte, Vector2 position, Color couleur)
{
    if (nbMessages == MAX_MESSAGES) {              // on oublie le plus ancien
        memmove(&messages[0], &messages[1], sizeof(Message) * (MAX_MESSAGES - 1));
        nbMessages--;
    }
    Message *m = &messages[nbMessages++];
    snprintf(m->texte, sizeof m->texte, "%s", texte);
    m->position = position;
    m->age = 0.0f;
    m->couleur = couleur;
}

// Message au-dessus de la tete du chevalier (utilise aussi par grilles.c)
void annoncerJoueur(const Player *p, const char *texte, Color couleur)
{
    Vector2 tete = { p->rect.x + p->rect.width / 2.0f, p->rect.y - 40.0f };
    annoncer(texte, tete, couleur);
}

void effacerMessagesObjets(void)
{
    nbMessages = 0;
    indice[0] = '\0';
}

// ===========================================================================
//  Inventaire
// ===========================================================================

// Range l'objet. Faux si l'inventaire est plein.
static bool ajouterInventaire(Player *p, int objet)
{
    const DefObjet *d = definitionObjet(objet);
    if (d == NULL) return false;

    // Equipement : directement porte si on n'a rien de ce type
    int *porte = (d->effet == EFFET_ARME) ? &p->arme :
                 (d->effet == EFFET_DEFENSE) ? &p->bouclier :
                 (d->effet == EFFET_VITESSE) ? &p->bottes : NULL;
    if (porte != NULL && *porte < 0) {
        *porte = objet;
        return true;
    }

    // Potions : sur une pile existante
    if (d->effet == EFFET_SOIN) {
        for (int i = 0; i < TAILLE_INVENTAIRE; i++) {
            if (p->inventaire[i].objet == objet && p->inventaire[i].quantite < MAX_PILE) {
                p->inventaire[i].quantite++;
                return true;
            }
        }
    }

    for (int i = 0; i < TAILLE_INVENTAIRE; i++) {
        if (p->inventaire[i].objet < 0) {
            p->inventaire[i].objet = objet;
            p->inventaire[i].quantite = 1;
            return true;
        }
    }
    return false;
}

static Vector2 teteJoueur(const Player *p)
{
    return (Vector2){ p->rect.x + p->rect.width / 2.0f, p->rect.y - 40.0f };
}

// Touche 1 a 5 : boire une potion ou changer d'equipement
static void utiliser(Player *p, int caseInv)
{
    CaseInventaire *c = &p->inventaire[caseInv];
    const DefObjet *d = definitionObjet(c->objet);
    if (d == NULL) return;

    if (d->effet == EFFET_SOIN) {
        if (p->pv >= PV_MAX) {
            annoncer("PV deja au maximum", teteJoueur(p), LIGHTGRAY);
            return;
        }
        p->pv += d->valeur;
        if (p->pv > PV_MAX) p->pv = PV_MAX;
        annoncer(TextFormat("+%d PV", d->valeur), teteJoueur(p), (Color){ 120, 230, 120, 255 });
        if (--c->quantite <= 0) c->objet = -1;
        return;
    }

    // Equipement : on echange avec celui qu'on porte
    int *porte = (d->effet == EFFET_ARME) ? &p->arme :
                 (d->effet == EFFET_DEFENSE) ? &p->bouclier : &p->bottes;
    int ancien = *porte;
    *porte = c->objet;
    c->objet = ancien;
    c->quantite = (ancien >= 0) ? 1 : 0;
    annoncer(TextFormat("Equipe : %s", d->nom), teteJoueur(p), GOLD);
}

// ===========================================================================
//  Coffres et objets au sol
// ===========================================================================

static Room *salleDe(Dungeon *d, Vector2 pieds)
{
    int gx = (int)floorf(pieds.x / (CELL_W * TILE_SIZE));
    int gy = (int)floorf(pieds.y / (CELL_H * TILE_SIZE));
    int index = findRoom(d, gx, gy);
    return index < 0 ? NULL : &d->rooms[index];
}

// Premiere potion de soin de la liste (pour le petit bonus des coffres)
static int potionSimple(void)
{
    for (int i = 0; i < nbDefs; i++)
        if (defs[i].effet == EFFET_SOIN) return i;
    return 0;
}

static void ouvrirCoffre(Room *r, ObjetDecor *coffre, int palier)
{
    coffre->ouvert = 1;
    // Un objet, et une chance sur deux d'avoir une potion en plus
    int nb = (rand() % 2 == 0) ? 2 : 1;
    for (int i = 0; i < nb && r->nbButin < MAX_BUTIN; i++) {
        ObjetSol *o = &r->butin[r->nbButin++];
        o->objet = (i == 0) ? tirerObjet(palier) : potionSimple();
        // il tombe devant le coffre (la case juste en dessous est toujours libre)
        o->x = (coffre->x + 0.5f) * TILE_SIZE + (nb == 2 ? (i == 0 ? -9.0f : 9.0f) : 0.0f);
        o->y = (coffre->y + 1.5f) * TILE_SIZE;
        o->age = -0.15f * i;                                // le 2e sort un peu apres
    }
}

void actualiserObjets(Player *p, Dungeon *d, float dt)
{
    indice[0] = '\0';
    for (int i = 0; i < nbMessages; ) {                    // les messages vieillissent
        messages[i].age += dt;
        if (messages[i].age >= DUREE_MESSAGE) {
            memmove(&messages[i], &messages[i + 1], sizeof(Message) * (nbMessages - i - 1));
            nbMessages--;
        } else i++;
    }
    if (p->pv <= 0) return;

    Vector2 pieds = { p->rect.x + p->rect.width / 2.0f, p->rect.y + p->rect.height / 2.0f };
    Room *r = salleDe(d, pieds);

    if (r != NULL) {
        // ---- Coffre a portee ----
        for (int i = 0; i < r->nbDecors; i++) {
            ObjetDecor *o = &r->decors[i];
            if (o->type != DECOR_COFFRE || o->ouvert) continue;
            Vector2 c = { (o->x + 0.5f) * TILE_SIZE, (o->y + 0.5f) * TILE_SIZE };
            if (hypotf(pieds.x - c.x, pieds.y - c.y) > 1.5f * TILE_SIZE) continue;

            positionIndice = (Vector2){ c.x, o->y * TILE_SIZE - 18.0f };
            if (r->nbMonstres > 0) {
                snprintf(indice, sizeof indice, "Battez les monstres !");
            } else {
                snprintf(indice, sizeof indice, "E : ouvrir");
                if (IsKeyPressed(KEY_E)) {
                    ouvrirCoffre(r, o, palierDonjon(d));
                    indice[0] = '\0';
                }
            }
        }

        // ---- Ramasser en marchant dessus ----
        for (int i = 0; i < r->nbButin; ) {
            ObjetSol *o = &r->butin[i];
            o->age += dt;
            bool pose = o->age > 0.6f;                      // fini de sauter
            if (pose && hypotf(pieds.x - o->x, pieds.y - o->y) < 22.0f) {
                const DefObjet *def = definitionObjet(o->objet);
                if (ajouterInventaire(p, o->objet)) {
                    annoncer(TextFormat("+ %s", def ? def->nom : "?"), teteJoueur(p), RAYWHITE);
                    r->butin[i] = r->butin[--r->nbButin];
                    continue;
                }
                if (indice[0] == '\0') {
                    snprintf(indice, sizeof indice, "Inventaire plein");
                    positionIndice = (Vector2){ o->x, o->y - 30.0f };
                }
            }
            i++;
        }
    }

    // ---- Touches 1 a 5 ----
    for (int i = 0; i < TAILLE_INVENTAIRE; i++)
        if (IsKeyPressed(KEY_ONE + i)) utiliser(p, i);
}

// ===========================================================================
//  Dessin
// ===========================================================================

static void dessinerIcone(Texture2D icones, int objet, Rectangle dest, Color teinte)
{
    const DefObjet *d = definitionObjet(objet);
    if (d == NULL) return;
    if (IsTextureValid(icones)) {
        Rectangle src = { d->icone * 16.0f, 0, 16, 16 };
        DrawTexturePro(icones, src, dest, (Vector2){0, 0}, 0.0f, teinte);
    } else {
        DrawRectangleRec(dest, d->effet == EFFET_SOIN ? RED : GRAY);
        DrawText(TextFormat("%c", d->nom[0]), (int)dest.x + 4, (int)dest.y + 2, 20, WHITE);
    }
}

void dessinerButin(const Dungeon *d, Texture2D icones, Camera2D camera)
{
    Vector2 a = GetScreenToWorld2D((Vector2){ 0, 0 }, camera);
    Vector2 b = GetScreenToWorld2D((Vector2){ (float)GetScreenWidth(), (float)GetScreenHeight() }, camera);
    int gx0 = (int)floorf(a.x / (CELL_W * TILE_SIZE)), gx1 = (int)floorf(b.x / (CELL_W * TILE_SIZE));
    int gy0 = (int)floorf(a.y / (CELL_H * TILE_SIZE)), gy1 = (int)floorf(b.y / (CELL_H * TILE_SIZE));
    float temps = (float)GetTime();

    for (int gy = gy0; gy <= gy1; gy++) {
        for (int gx = gx0; gx <= gx1; gx++) {
            int index = findRoom(d, gx, gy);
            if (index < 0) continue;
            const Room *r = &d->rooms[index];

            for (int i = 0; i < r->nbButin; i++) {
                const ObjetSol *o = &r->butin[i];
                if (o->age < 0.0f) continue;
                // Saut : sort du coffre, monte puis retombe ; ensuite il flotte doucement
                float hauteur;
                if (o->age < 0.6f) {
                    float t = o->age / 0.6f;
                    hauteur = 40.0f * 4.0f * t * (1.0f - t) + 24.0f * (1.0f - t);
                } else {
                    hauteur = 3.0f + 2.0f * sinf(temps * 4.0f + o->x);
                }
                DrawEllipse((int)o->x, (int)o->y + 6, 9, 3, Fade(BLACK, 0.3f));
                // petit halo pour qu'on le remarque
                DrawCircleV((Vector2){ o->x, o->y - hauteur }, 13, Fade((Color){ 255, 230, 140, 255 }, 0.18f));
                Rectangle dest = { o->x - 12, o->y - hauteur - 12, 24, 24 };
                dessinerIcone(icones, o->objet, dest, WHITE);
            }
        }
    }
}

static void texteCentre(const char *texte, Vector2 pos, int taille, Color couleur)
{
    int largeur = MeasureText(texte, taille);
    DrawText(texte, (int)pos.x - largeur / 2 + 1, (int)pos.y + 1, taille, Fade(BLACK, couleur.a / 255.0f));
    DrawText(texte, (int)pos.x - largeur / 2, (int)pos.y, taille, couleur);
}

void dessinerMessagesObjets(void)
{
    for (int i = 0; i < nbMessages; i++) {
        const Message *m = &messages[i];
        float t = m->age / DUREE_MESSAGE;
        Vector2 pos = { m->position.x, m->position.y - 26.0f * t - 12.0f * i };
        texteCentre(m->texte, pos, 10, Fade(m->couleur, 1.0f - t * t));
    }
    if (indice[0] != '\0') {
        float pulsation = 0.75f + 0.25f * sinf((float)GetTime() * 6.0f);
        texteCentre(indice, positionIndice, 10, Fade(RAYWHITE, pulsation));
    }
}

static void cadre(int x, int y, int taille, Color bord)
{
    Color fond = { 27, 16, 36, 230 };
    DrawRectangle(x - 2, y - 2, taille + 4, taille + 4, (Color){ 12, 8, 18, 255 });
    DrawRectangle(x, y, taille, taille, bord);
    DrawRectangle(x + 2, y + 2, taille - 4, taille - 4, fond);
}

void dessinerInventaire(const Player *p, Texture2D icones)
{
    const int taille = 52, ecart = 8, petit = 44, ecartPetit = 16;
    int largeur = TAILLE_INVENTAIRE * taille + (TAILLE_INVENTAIRE - 1) * ecart;
    int x0 = (GetScreenWidth() - largeur) / 2;
    int y = GetScreenHeight() - 54 - 16 - taille;       // juste au-dessus de la barre de PV
    int ex = x0 - 3 * petit - 2 * ecartPetit - 24;      // equipement, a gauche
    int sx = x0 + largeur + 20;                         // statistiques, a droite

    // Fond sombre derriere toute la barre, pour qu'elle se lise sur n'importe quel decor
    DrawRectangle(ex - 12, y - 22, (sx + 120) - (ex - 12), taille + 30, Fade((Color){ 14, 10, 22, 255 }, 0.80f));

    // ---- 5 cases (touches 1 a 5) ----
    for (int i = 0; i < TAILLE_INVENTAIRE; i++) {
        int x = x0 + i * (taille + ecart);
        cadre(x, y, taille, (Color){ 222, 174, 98, 255 });
        const CaseInventaire *c = &p->inventaire[i];
        if (c->objet >= 0) {
            dessinerIcone(icones, c->objet, (Rectangle){ x + 6.0f, y + 6.0f, taille - 12.0f, taille - 12.0f }, WHITE);
            if (c->quantite > 1) {
                const char *q = TextFormat("x%d", c->quantite);
                DrawText(q, x + taille - 6 - MeasureText(q, 14), y + taille - 17, 14, RAYWHITE);
            }
        }
        DrawText(TextFormat("%d", i + 1), x + 5, y + 4, 12, (Color){ 255, 235, 194, 200 });
    }

    // ---- Equipement porte, a gauche ----
    int ey = y + (taille - petit);
    int porte[3] = { p->arme, p->bouclier, p->bottes };
    const char *noms[3] = { "Arme", "Bouclier", "Bottes" };
    for (int k = 0; k < 3; k++) {
        int x = ex + k * (petit + ecartPetit);
        cadre(x, ey, petit, porte[k] >= 0 ? GOLD : (Color){ 90, 76, 104, 255 });
        if (porte[k] >= 0)
            dessinerIcone(icones, porte[k], (Rectangle){ x + 4.0f, ey + 4.0f, petit - 8.0f, petit - 8.0f }, WHITE);
        int l = MeasureText(noms[k], 10);
        DrawText(noms[k], x + petit / 2 - l / 2, ey - 14, 10, (Color){ 255, 235, 194, 255 });
    }

    // ---- Statistiques, a droite ----
    DrawText(TextFormat("Degats  %d", DEGATS_JOUEUR + bonusArme(p)), sx, y + 4, 14, RAYWHITE);
    DrawText(TextFormat("Defense %d%%", reductionDegats(p)), sx, y + 20, 14, RAYWHITE);
    DrawText(TextFormat("Vitesse +%d%%", bonusVitesse(p)), sx, y + 36, 14, RAYWHITE);
}