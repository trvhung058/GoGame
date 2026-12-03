#include "raylib.h"
#include "game.h"
#include <iostream>

const int W = 1500;
const int H = 1000;

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(W, H, "Go Game");
    InitAudioDevice();

    SetTargetFPS(60); 

    {
        Game game;

        while (!WindowShouldClose() && !game.ShouldClose()) {
            game.Update();   
            
            BeginDrawing();

            ClearBackground(RAYWHITE);

            game.Draw();  
            
            EndDrawing();
        }
    }

    CloseAudioDevice();
    CloseWindow();
    return 0;
}
