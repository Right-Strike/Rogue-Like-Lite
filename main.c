#include "raylib.h"
#include <stdio.h>
#include <stdbool.h>
#include "dungeon.h"
#include <stdlib.h>
#include <time.h>




//Menu jeu
void Menu(){
    DrawRectangle(0,0,GetScreenWidth(),GetScreenHeight(),WHITE);
    DrawText("Welcome to Rogue Like MMO!", 190, 200, 20, ORANGE);         
}

void sauvegardeRoom(Room* ls,int taille){

    for(int i = 0;i<taille;i++){
         //laisser la salle sur l'écran sans la supprimer
        drawRoom(&ls[i]);
        ls[i].visible = true;
    }
}


void InitPlayer(int x,int y){
    //Texture joueur
    Texture2D player = LoadTexture("blue.png");
    player.width = 10;
    player.height = 10;
    DrawTexture(player,x,y,WHITE);
    
}

int main(void)
{
    // Initialisation du hasard
    srand(time(NULL));

    //variable
    bool affiche = true;

    //liste de room à sauvegarder
    Room* saveRoom = malloc(sizeof(Room)*100);
    int taillesaveRoom = 0;

    // Création d'une salle de debut
    Room room;

    generateRoom(&room, NO_ENTRANCE);

    room.visible = true;

    //ajout de la room dans les room sauvegarder
    saveRoom[taillesaveRoom] = room;
    taillesaveRoom++;
    

    // Initialisation de la fenêtre

    InitWindow(800, 450, "Rogue Like MMO");

    SetTargetFPS(60);


    BeginDrawing();

    Menu();

    EndDrawing();

    //init player
    int player_x = 0;
    int player_y = 0;

    // Boucle principale
    while (!WindowShouldClose())
    {

        //section de dessin
        BeginDrawing();

        // Générer une nouvelle salle avec R
        if (IsKeyPressed(KEY_R))
        {   
            ClearBackground(BLACK);
            generateRoom(&room, NO_ENTRANCE);
            sauvegardeRoom(saveRoom,taillesaveRoom);
        }

        if(IsKeyPressed(KEY_ENTER) && affiche){
            affiche = false;
            ClearBackground(BLACK);
            sauvegardeRoom(saveRoom,taillesaveRoom);
            InitPlayer(0,0);
        }

        //faire aller le joueur à droite
        if(IsKeyPressed(KEY_D)){

            //remettre objet sauvegarder
            ClearBackground(BLACK);
            sauvegardeRoom(saveRoom,taillesaveRoom);

            //deplacer joueur
            player_x += 10;
            InitPlayer(player_x,player_y);
        }

        //faire aller le joueur a gauche
        if(IsKeyPressed(KEY_A)){
            ClearBackground(BLACK);
            sauvegardeRoom(saveRoom,taillesaveRoom);

            //deplacer joueur
            player_x -= 10;
            InitPlayer(player_x,player_y);
        }   

        //faire aller la joueur en bas
        if(IsKeyPressed(KEY_S)){
            ClearBackground(BLACK);
            sauvegardeRoom(saveRoom,taillesaveRoom);

            //deplacer le joueur
            player_y += 10;
            InitPlayer(player_x,player_y);

        }

        //faire aller la joueur en haut
        if(IsKeyPressed(KEY_W)){
            ClearBackground(BLACK);
            sauvegardeRoom(saveRoom,taillesaveRoom);

            //deplacer joueur
            player_y -= 10;
            InitPlayer(player_x,player_y);
        }
            
        EndDrawing();
    }

    // Fermeture
    CloseWindow();

    return 0;
}
