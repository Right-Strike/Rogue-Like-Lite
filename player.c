#include "player.h"
#include "objets.h"

#include <math.h>
#include <stdio.h>

// La planche d'attaque contient trois colonnes et deux lignes.
#define LARGEUR_POSE 96
#define HAUTEUR_POSE 64
#define LIGNE_PIEDS  55
#define NB_POSES     6
#define POSE_IMPACT  3   // quatrieme pose, numerotation a partir de 0

void resetPlayer(Player *p)
{
    p->rect = (Rectangle){ 0, 0, HITBOX_W, HITBOX_H };
    p->regardeAGauche = false;

    p->direction = VERS_DROITE;
    p->directionAttaque = VERS_DROITE;
    p->vitesse = (Vector2){ 0.0f, 0.0f };
    p->distanceAnim = 0.0f;
    p->appuyait = false;
    for (int i = 0; i < MAX_POUSSIERE; i++) p->poussiere[i].age = 1.0f;   // aucune

    p->enMouvement = false;
    p->frame = 0;
    p->pv = PV_MAX;
    p->tempsImpact = 0.0f;
    p->enAttaque = false;
    p->tempsAttaque = 0.0f;
    p->rechargeAttaque = 0.0f;

    for (int i = 0; i < TAILLE_INVENTAIRE; i++) {
        p->inventaire[i].objet = -1;
        p->inventaire[i].quantite = 0;
    }
    p->arme = p->bouclier = p->bottes = -1;
}

void blesserJoueur(Player *p, int degats)
{
    if (p->pv <= 0 || degats <= 0) return;
    // Le bouclier retire un pourcentage des degats (au moins 1 degat passe)
    degats = degats * (100 - reductionDegats(p)) / 100;
    if (degats < 1) degats = 1;
    p->pv -= degats;
    if (p->pv < 0) p->pv = 0;
    p->tempsImpact = 0.16f;
}

void initPlayer(Player *p)
{
    resetPlayer(p);
    p->texture = LoadTexture(IMAGE_JOUEUR);
    p->textureChargee = IsTextureValid(p->texture);
    p->textureAttaque = LoadTexture(IMAGE_ATTAQUE);
    if (IsTextureValid(p->textureAttaque)) {
        SetTextureFilter(p->textureAttaque, TEXTURE_FILTER_POINT);
    } else {
        fprintf(stderr, "Impossible de charger %s depuis %s\n",
                IMAGE_ATTAQUE, GetWorkingDirectory());
    }

    if (p->textureChargee) {
        SetTextureFilter(p->texture, TEXTURE_FILTER_POINT);   // pixels nets
    } else {
        fprintf(stderr, "Impossible de charger %s depuis %s\n",
                IMAGE_JOUEUR, GetWorkingDirectory());
    }
}

void placePlayerInRoom(Player *p, const Room *room)
{
    Vector2 centre = roomCenter(room);
    p->rect.x = centre.x - p->rect.width / 2.0f;
    p->rect.y = centre.y - p->rect.height / 2.0f;
}

// Vrai si le rectangle touche un mur ou le vide
static bool collisionMur(const Dungeon *d, Rectangle position)
{
    // On ne teste que les tuiles touchees par le rectangle
    int x0 = (int)floorf(position.x / TILE_SIZE);
    int y0 = (int)floorf(position.y / TILE_SIZE);
    int x1 = (int)floorf((position.x + position.width - 0.01f) / TILE_SIZE);
    int y1 = (int)floorf((position.y + position.height - 0.01f) / TILE_SIZE);

    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            if (isSolid(d, x, y)) {
                return true;
            }
        }
    }

    return false;
}

static void deplacer(Player *p, const Dungeon *d, float dx, float dy)
{
    // Tester les axes separement permet de glisser le long d'un mur.
    if (dx != 0.0f) {
        Rectangle position = p->rect;
        position.x += dx;

        if (!collisionMur(d, position)) {
            p->rect.x = position.x;
        } else {
            p->vitesse.x = 0.0f;   // contre un mur : on ne garde pas l'elan
        }
    }

    if (dy != 0.0f) {
        Rectangle position = p->rect;
        position.y += dy;

        if (!collisionMur(d, position)) {
            p->rect.y = position.y;
        } else {
            p->vitesse.y = 0.0f;
        }
    }
}

// Les jambes avancent selon la distance parcourue : elles ralentissent quand
// le chevalier freine, et il ne "patine" jamais sur place.
static void animer(Player *p, float vitesse, float dt)
{
    if (vitesse > 15.0f) {
        p->enMouvement = true;
        p->distanceAnim += vitesse * dt;
        p->frame = 1 + (int)(p->distanceAnim / PAS_ANIMATION) % IMAGES_MARCHE_JOUEUR;
    } else {
        p->enMouvement = false;
        p->distanceAnim = 0.0f;
        p->frame = 0;                    // image de repos
    }
}

static void souleverPoussiere(Player *p)
{
    float piedsX = p->rect.x + p->rect.width / 2.0f;
    float piedsY = p->rect.y + p->rect.height;
    int places = 3;
    for (int i = 0; i < MAX_POUSSIERE && places > 0; i++) {
        if (p->poussiere[i].age < 0.45f) continue;          // deja utilisee
        p->poussiere[i].position = (Vector2){ piedsX - 6.0f + 6.0f * (3 - places), piedsY - 2.0f };
        p->poussiere[i].age = 0.0f;
        places--;
    }
}

void updatePlayer(Player *p, const Dungeon *d)
{
    float dt = GetFrameTime();
    float dx = 0.0f;
    float dy = 0.0f;

    // KEY_W/A/S/D = touches Z/Q/S/D sur un clavier AZERTY
    if (IsKeyDown(KEY_A)) dx -= 1.0f;
    if (IsKeyDown(KEY_D)) dx += 1.0f;
    if (IsKeyDown(KEY_W)) dy -= 1.0f;
    if (IsKeyDown(KEY_S)) dy += 1.0f;
    bool appuie = (dx != 0.0f || dy != 0.0f);

    // Direction du regard : on la garde pendant un coup.
    // En diagonale, c'est l'horizontale qui compte (le dessin est de profil).
    if (!p->enAttaque && appuie) {
        if (dx != 0.0f) {
            p->direction = dx < 0.0f ? VERS_GAUCHE : VERS_DROITE;
            p->regardeAGauche = dx < 0.0f;
        } else {
            p->direction = dy < 0.0f ? VERS_HAUT : VERS_BAS;
        }
    }

    // En diagonale, garder la meme vitesse totale.
    if (dx != 0.0f && dy != 0.0f) {
        dx *= 0.70710678f;  // 1 / racine de 2
        dy *= 0.70710678f;
    }

    // Inertie : la vitesse se rapproche peu a peu de la vitesse voulue
    float avant = hypotf(p->vitesse.x, p->vitesse.y);
    float k = (appuie ? ACCELERATION : FREINAGE) * dt;
    if (k > 1.0f) k = 1.0f;
    float vitesseMax = VITESSE_JOUEUR * (1.0f + bonusVitesse(p) / 100.0f);   // bottes
    p->vitesse.x += (dx * vitesseMax - p->vitesse.x) * k;
    p->vitesse.y += (dy * vitesseMax - p->vitesse.y) * k;
    if (!appuie && fabsf(p->vitesse.x) < 3.0f) p->vitesse.x = 0.0f;
    if (!appuie && fabsf(p->vitesse.y) < 3.0f) p->vitesse.y = 0.0f;

    deplacer(p, d, p->vitesse.x * dt, p->vitesse.y * dt);
    float vitesse = hypotf(p->vitesse.x, p->vitesse.y);

    // Un peu de poussiere quand il demarre et quand il lache la touche en courant
    bool demarre = appuie && avant < 15.0f;
    bool freine = !appuie && p->appuyait && avant > VITESSE_JOUEUR * 0.6f;
    if (demarre || freine) souleverPoussiere(p);
    p->appuyait = appuie;
    for (int i = 0; i < MAX_POUSSIERE; i++)
        if (p->poussiere[i].age < 1.0f) p->poussiere[i].age += dt;

    animer(p, vitesse, dt);
}

bool actualiserAttaqueJoueur(Player *p, float dt)
{
    p->rechargeAttaque = fmaxf(0.0f, p->rechargeAttaque - dt);

    if (p->enAttaque) {
        float precedent = p->tempsAttaque;
        p->tempsAttaque += dt;
        const float impact = POSE_IMPACT * DUREE_POSE_ATTAQUE;

        // Tester le franchissement de l'instant d'impact, meme a faible FPS.
        if (precedent < impact && p->tempsAttaque >= impact) {
            if (p->tempsAttaque >= impact + DUREE_POSE_ATTAQUE) {
                p->tempsAttaque = impact;  // rendre la pose au moins une fois
            }
            return true;
        }

        if (p->tempsAttaque >= NB_POSES * DUREE_POSE_ATTAQUE) {
            p->enAttaque = false;
            p->tempsAttaque = 0.0f;
        }
    }

    // Une pression pendant la recharge est ignoree. Maintenir Espace ne repete pas le coup.
    if (!p->enAttaque && p->rechargeAttaque <= 0.000001f && IsKeyPressed(KEY_SPACE)) {
        p->enAttaque = true;
        p->tempsAttaque = 0.0f;
        p->rechargeAttaque = COOLDOWN_ATTAQUE;
        p->directionAttaque = p->direction;
    }
    return false;
}

void drawPlayer(const Player *p)
{
    float piedsX = p->rect.x + p->rect.width / 2.0f;   // milieu des pieds
    float piedsY = p->rect.y + p->rect.height;         // bas des pieds
    Color teinte = p->tempsImpact > 0.0f ? (Color){255, 104, 104, 255} : WHITE;

    // Poussiere soulevee au demarrage et au freinage
    for (int i = 0; i < MAX_POUSSIERE; i++) {
        float a = p->poussiere[i].age / 0.45f;
        if (a >= 1.0f) continue;
        float r = 4.0f + 9.0f * a;
        DrawEllipse((int)p->poussiere[i].position.x, (int)(p->poussiere[i].position.y - 6.0f * a),
                    r, r * 0.6f, Fade((Color){ 170, 170, 185, 255 }, 0.6f * (1.0f - a)));
    }

    // Petite fente vers le bas ou le haut pendant un coup vertical
    if (p->enAttaque && p->tempsAttaque < 0.15f) {
        if (p->directionAttaque == VERS_HAUT) piedsY -= 3.0f;
        if (p->directionAttaque == VERS_BAS)  piedsY += 3.0f;
    }

    // Ombre sous les pieds (donne l'impression de relief)
    DrawEllipse((int)piedsX, (int)piedsY,
                TAILLE_SPRITE * 0.3f, TAILLE_SPRITE * 0.08f,
                Fade(BLACK, 0.35f));

    if (p->enAttaque && IsTextureValid(p->textureAttaque)) {
        int pose = (int)(p->tempsAttaque / DUREE_POSE_ATTAQUE);
        if (pose >= NB_POSES) pose = NB_POSES - 1;
        Rectangle source = {
            (pose % 3) * LARGEUR_POSE, (pose / 3) * HAUTEUR_POSE,
            LARGEUR_POSE, HAUTEUR_POSE
        };
        if (p->regardeAGauche) source.width = -source.width;

        // Garder les pieds au sol et laisser de la place a la lame des deux cotes.
        float echelle = TAILLE_SPRITE / FRAME_SIZE;
        Rectangle dest = {
            piedsX - LARGEUR_POSE * echelle / 2.0f,
            piedsY - LIGNE_PIEDS * echelle,
            LARGEUR_POSE * echelle, HAUTEUR_POSE * echelle
        };
        DrawTexturePro(p->textureAttaque, source, dest, (Vector2){0, 0}, 0.0f, teinte);
    } else if (p->textureChargee) {
        // Image de l'animation de marche
        Rectangle source = {
            (float)(p->frame * FRAME_SIZE), 0, FRAME_SIZE, FRAME_SIZE
        };

        // Le dessin d'origine regarde vers la droite.
        if (p->regardeAGauche) {
            source.width = -source.width;
        }

        // Le chevalier est dessine centre sur la hitbox, les pieds en bas
        Rectangle dest = {
            piedsX - TAILLE_SPRITE / 2.0f,
            piedsY - TAILLE_SPRITE,
            TAILLE_SPRITE, TAILLE_SPRITE
        };

        DrawTexturePro(p->texture, source, dest, (Vector2){ 0, 0 }, 0.0f, teinte);
    } else {
        DrawRectangleRec(p->rect, p->tempsImpact > 0.0f ? RED : BLUE);
    }

    // Arc d'epee pour les coups vers le haut et vers le bas.
    // (A gauche et a droite, la planche d'attaque montre deja le coup.)
    if (p->enAttaque && (p->directionAttaque == VERS_HAUT || p->directionAttaque == VERS_BAS)) {
        float t = p->tempsAttaque / (NB_POSES * DUREE_POSE_ATTAQUE);   // 0 -> 1
        float balayage = fminf(1.0f, t * 2.2f);
        float debut = (p->directionAttaque == VERS_HAUT) ? 195.0f : 15.0f;
        float fin = debut + 150.0f * balayage;
        Vector2 centre = { piedsX, piedsY - 22.0f };
        float alpha = 1.0f - t;
        DrawRing(centre, 31.0f, 38.0f, debut, fin, 24, Fade(WHITE, 0.9f * alpha));
        DrawRing(centre, 28.0f, 31.0f, debut, fin, 24, Fade((Color){ 150, 200, 255, 255 }, 0.5f * alpha));
    }
}

void unloadPlayer(Player *p)
{
    if (IsTextureValid(p->textureAttaque)) {
        UnloadTexture(p->textureAttaque);
        p->textureAttaque = (Texture2D){0};
    }
    if (p->textureChargee) {
        UnloadTexture(p->texture);
        p->textureChargee = false;
    }
}

Vector2 playerCenter(const Player *p)
{
    // Centre du dessin (et pas seulement des pieds) pour la camera
    return (Vector2){ p->rect.x + p->rect.width / 2.0f,
                      p->rect.y + p->rect.height - TAILLE_SPRITE / 2.0f };
}

