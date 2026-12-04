#pragma once
#include <future>
#include <vector>
#include <atomic>
#include "raylib.h"
#include "types.h"     
#include "game_engine.h"
#include "board.h" 
#include "UI.h"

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
        Button GameplaySettingButton;
        Button MainMenuButton;

        // Scoring / Dead-group review buttons
        Button AcceptButton;
        Button ResumeButton;

        int selectedBoardSize = 19;
        AIDifficulty aiDifficulty = AIDifficulty::Easy;
        float aiThinkTimer = 0.0f;
        bool aiThinking = false;
        bool hasActiveSession = false;
        std::future<Move> aiFuture;
        std::atomic<bool> aiCancelRequested{ false };
        bool hasPendingPointlessWarning = false;
        Point pendingWarningCell{ 0, 0 };
        std::string loadErrorMessage;
        double loadErrorExpireTime = 0.0;

        // Audio
        Sound clickSound{};
        Sound confirmationSound{};
        Sound endgameSound{};
        std::vector<Sound> stonePlaceSounds;
        std::vector<Music> menuMusics;
        int selectedMenuMusic = 0; // 0: Track 1, 1: Track 2, 2: Off
        int musicVolume = 70;      // 0 - 100
        int sfxVolume = 85;        // 0 - 100
        int draggingSlider = 0;    // 0: none, 1: music, 2: sfx
        bool bgmPausedForEndgame = false;

        enum Scene {
            MENU,
            SETTING,
            MODE,
            DIFFICULTY,
            SIZE,
            PVP,
            PVE,
            EXIT
        } currentScreen, returnScreen = MENU;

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
        void CancelPendingAI();

        void HandleInput();

        void LoadAudioAssets();
        void UnloadAudioAssets();
        void ApplyAudioVolumes();
        void UpdateAudio();
        void PlayMoveSounds(const Move& move, int prevCapturedTotal);
        void LoadSettings();
        void SaveSettings() const;

        void DrawPageTitle(const char* title);

    public:
        Game();
        ~Game();

        void Update(); 
        void Draw();  

        bool ShouldClose() const { return currentScreen == EXIT; }
};
