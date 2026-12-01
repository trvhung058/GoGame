#pragma once
#include <vector>
#include "raylib.h"
#include "types.h"     
#include "game_engine.h"
#include "board.h" 
#include "UI.h"

enum class AIDifficulty {
    Easy,
    Medium,
    Hard,
    Ultimate
};

class Game {
    private:
        Board board;
        GameSession session;

        UI background;
        UI logo;
        Font titleFont;
        Font textFont;

        // Menu buttons
        Button ContinueButton;
        Button LoadButton;
        Button NewGameButton;
        Button SettingButton;
        Button ExitButton;

        // Size selection buttons
        Button Size9Button;
        Button Size13Button;
        Button Size19Button;
        Button BackFromSizeButton;

        // Mode selection buttons
        Button PvPButton;
        Button PvEButton;
        Button BackFromModeButton;

        // AI Difficulty buttons
        Button EasyButton;
        Button MediumButton;
        Button HardButton;
        Button UltimateButton;
        Button BackFromDiffButton;
        
        Button BackFromSettingButton;

        // Gameplay buttons
        Button PassButton;
        Button UndoButton;
        Button RedoButton;
        Button ResignButton;
        Button SaveButton;
        Button ResetButton;
        Button MainMenuButton;

        // Scoring / Dead-group review buttons
        Button AcceptButton;
        Button ResumeButton;

        int selectedBoardSize = 19;
        AIDifficulty aiDifficulty = AIDifficulty::Easy;
        float aiThinkTimer = 0.0f;
        bool hasPendingPointlessWarning = false;
        Point pendingWarningCell{ 0, 0 };
        std::string loadErrorMessage;
        double loadErrorExpireTime = 0.0; 

        enum Scene {
            MENU,
            SETTING,
            MODE,
            DIFFICULTY,
            SIZE,
            PVP,
            PVE,
            EXIT
        } currentScreen;

        void UpdateMenu();
        void DrawMenu();

        void UpdateSelectSize();
        void DrawSelectSize();

        void UpdateSelectMode();
        void DrawSelectMode();

        void UpdateSelectDifficulty();
        void DrawSelectDifficulty();

        void UpdateSetting();
        void DrawSetting();

        void UpdateGameplay();
        void DrawGameplay();

        void UpdateTerritoty();
        void DrawTerritoty();

        void UpdateDeadGroup();
        void DrawDeadGroup();

        void HandleAITurn();

        void HandleInput();

        void DrawPageTitle(const char* title);

    public:
        Game();
        ~Game();

        void Update(); 
        void Draw();  

        bool ShouldClose() const { return currentScreen == EXIT; }
};
