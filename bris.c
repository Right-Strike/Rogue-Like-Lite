#include "bris.h"
#include <math.h>

// Deux coups rapproches peuvent laisser des debris en meme temps.
#define MAX_BRIS (2 * MAX_PAR_SALLE)
#define DUREE_BRIS 0.92f

typedef struct {
    Vector2 sol;
    TypeMonstre type;
    bool retourne;
    float sens, age;
} Bris;

static Bris effets[MAX_BRIS];
static int total;

void effacerBris(void) { total = 0; }

void briserSquelette(const Monster *m, bool versGauche)
{
    if (total >= MAX_BRIS) return;
    effets[total++] = (Bris){
        .sol = {m->centre.x, m->centre.y + TAILLE_MONSTRE * 0.5f},
        .type = m->type, .retourne = m->regardeAGauche,
        .sens = versGauche ? -1.0f : 1.0f
    };
}

void avancerBris(float dt)
{
    for (int i = total - 1; i >= 0; i--) {
        effets[i].age += dt;
        if (effets[i].age >= DUREE_BRIS) effets[i] = effets[--total];
    }
}

// Vol sous la gravite, puis petit rebond amorti. Calcul a partir du temps
// ecoule pour que la trajectoire reste identique quel que soit le framerate.
static float hauteur(float h, float v, float t)
{
    const float g = 510;
    float vitesseSol = sqrtf(v*v + 2*g*h);
    float arrivee = (v + vitesseSol) / g;
    if (t <= arrivee) return h + v*t - 0.5f*g*t*t;
    t -= arrivee;
    return fmaxf(0, 0.26f*vitesseSol*t - 0.5f*g*t*t);
}

static void os(Vector2 p, float angle, float longueur, float taille, float alpha)
{
    Vector2 axe = {cosf(angle), sinf(angle)};
    Vector2 a = {p.x - axe.x*longueur, p.y - axe.y*longueur};
    Vector2 b = {p.x + axe.x*longueur, p.y + axe.y*longueur};
    Color encre = Fade((Color){33, 17, 43, 255}, alpha);
    Color ivoire = Fade((Color){255, 227, 181, 255}, alpha);
    for (int i = 0; i < 2; i++) {
        float r = taille * (i ? 1.65f : 2.85f);
        Color c = i ? ivoire : encre;
        DrawLineEx(a, b, (i ? 2 : 4)*taille, c);
        for (int cote = -1; cote <= 1; cote += 2) {
            float x = cote * axe.y * taille * 1.2f;
            float y = cote * axe.x * taille * 1.2f;
            DrawCircleV((Vector2){a.x-x, a.y+y}, r, c);
            DrawCircleV((Vector2){b.x-x, b.y+y}, r, c);
        }
    }
}

static void dessinerUnBris(const Bris *e, Texture2D texture)
{
    const Color teintes[] = {{246,94,58,255},{123,220,88,255},{211,98,255,255}};
    float t = e->age, s = TAILLE_MONSTRE / 28.0f;
    float alpha = fminf(1, (DUREE_BRIS - t) / 0.24f);
    float derape = 1 - expf(-5*t);

    // Eclats de tissu et etincelles au moment du coup.
    if (t < 0.36f) {
        float f = t / 0.36f;
        for (int i = 0; i < 14; i++) {
            float a = i * 2.4f;
            float r = (7 + (1 - (1-f)*(1-f)) * (20 + 6*(i%4))) * s;
            float x = e->sol.x + cosf(a)*r + e->sens*13*f*s;
            float y = e->sol.y - 20*s + sinf(a)*r*0.68f + 12*f*f*s;
            Color couleur = i%3 ? teintes[e->type] : (Color){255,239,181,255};
            DrawRectanglePro((Rectangle){x,y,4*s,7*s}, (Vector2){2*s,3*s},
                             a*RAD2DEG + f*210, Fade(couleur,1-f));
        }
    }

    // Les os se separent, pivotent et retombent autour du point d'impact.
    const float portee[] = {-23, 39, -9, 29, 6};
    for (int k = 0; k < 5; k++) {
        float z = hauteur(12 + 3*(k%3), 54 + 13*(k%4), t);
        float x = e->sol.x + e->sens * s * portee[k] * derape;
        float y = e->sol.y + s * (4*(k%3) - 5);
        DrawEllipse((int)x, (int)y, 7*s, 2*s, Fade(BLACK, 0.26f*alpha));
        float a = k*1.35f + e->sens*(k%2 ? 1 : -1)*(10+k)*fminf(t,0.56f);
        os((Vector2){x, y-s*(z+3)}, a, (5+k%3)*s, s, alpha);
    }

    // Le crane provient directement de la pose de repos de chaque personnage.
    // Le chapeau du magicien reste accroche a sa tete.
    Rectangle cadres[] = {{30,76,31,24}, {30,74,31,25}, {28,66,34,35}};
    Rectangle src = cadres[e->type];
    float w = src.width*s, h = src.height*s;
    if (e->retourne) src.width = -src.width;
    float x = e->sol.x + e->sens*s*(21*derape + 12*fminf(t,0.64f));
    float z = hauteur(23, 72, t);
    float y = e->sol.y - s * (z + 11);
    DrawEllipse((int)x, (int)e->sol.y, 13*s, 4*s, Fade(BLACK, 0.35f*alpha));
    float angle = e->sens * (410*fminf(t,0.48f) + 165*fminf(0.19f,fmaxf(0,t-0.48f)));
    if (IsTextureValid(texture))
        DrawTexturePro(texture, src, (Rectangle){x,y,w,h},
                       (Vector2){w/2,h/2}, angle, Fade(WHITE,alpha));

    if (t < 0.09f) {
        Vector2 centre = {e->sol.x, e->sol.y-19*s};
        float k = t/0.09f;
        DrawRing(centre, s*(3+18*k), s*(8+18*k), 0,360,16,Fade(RAYWHITE,1-k));
    }
}

void dessinerBris(const TexturesMonstres *textures)
{
    for (int i = 0; i < total; i++)
        dessinerUnBris(&effets[i], textures->personnages[effets[i].type]);
}
