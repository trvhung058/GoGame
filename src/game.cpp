#include "game.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <exception>
#include <fstream>
#include <limits>
#include <string>
#include <sstream>
#include <iomanip>
#include <nlohmann/json.hpp>
#include "save_load.h"
#include "ai.h"
#include "file_dialog.h"

Game::Game(){
    bool hasSavedGame = loadGame("savegame.json", session);
    if (hasSavedGame) {
        aiDifficulty = session.aiDifficulty;
        hasActiveSession = true;
    }
    if (!hasSavedGame) {
        createInitialState(session.currentState, 19);
        initializePositionHistory(session);
    }

    selectedBoardSize = static_cast<int>(session.currentState.board.size());
    board.SetBoardSize(selectedBoardSize);

    board.LoadAllAssets();

    background.LoadAssets("assets/go-jeu_blur.jpg");
    background.SetPosition(0, 0);

    int screenWidth = GetScreenWidth();

    logo.LoadAssets("assets/UI/icon258.png");
    std::pair<int, int> logoSize = logo.GetSize();
    logo.SetPosition((screenWidth - logoSize.first) / 2, 70);

    const char *btnUnhovered300 = "assets/button/button_unhovered_300.png";
    const char *btnHovered300 = "assets/button/button_hovered_300.png";
    const char *btnUnhovered200 = "assets/button/button_unhovered_200.png";
    const char *btnHovered200 = "assets/button/button_hovered_200.png";
    const char *btnSettingUnhovered = "assets/button/setting_button_150_unhovered.png";
    const char *btnSettingHovered = "assets/button/setting_button_150_hovered.png";
    const char *fontPath = "assets/Font/NotoSerif-Bold.ttf";

    titleFont = LoadFontEx(fontPath, 128, 0, 0);
    SetTextureFilter(titleFont.texture, TEXTURE_FILTER_BILINEAR);

    textFont = LoadFontEx(fontPath, 64, 0, 0);
    SetTextureFilter(textFont.texture, TEXTURE_FILTER_BILINEAR);

    // ----------------- Menu Buttons (300px) -----------------
    ContinueButton.LoadAssets(btnUnhovered300, btnHovered300);
    ContinueButton.LoadFonts(fontPath);
    ContinueButton.SetText("Continue");

    LoadButton.LoadAssets(btnUnhovered300, btnHovered300);
    LoadButton.LoadFonts(fontPath);
    LoadButton.SetText("Load Game");

    NewGameButton.LoadAssets(btnUnhovered300, btnHovered300);
    NewGameButton.LoadFonts(fontPath);
    NewGameButton.SetText("New Game");

    SettingButton.LoadAssets(btnSettingUnhovered, btnSettingHovered);
    SettingButton.SetText("");

    ExitButton.LoadAssets(btnUnhovered300, btnHovered300);
    ExitButton.LoadFonts(fontPath);
    ExitButton.SetText("Exit");

    std::pair<float, float> texSize = NewGameButton.GetSize();
    std::pair<float, float> settingSize = SettingButton.GetSize();
    float startX = (screenWidth - texSize.first) / 2.0f;
    float startY = 360.0f;
    float spacing = texSize.second + 15.0f;

    ContinueButton.SetPosition(startX, startY);
    LoadButton.SetPosition(startX, startY + spacing);
    NewGameButton.SetPosition(startX, startY + spacing * 2.0f);
    ExitButton.SetPosition(startX, startY + spacing * 3.0f);
    SettingButton.SetPosition(40.0f, GetScreenHeight() - settingSize.second - 40.0f);

    // ----------------- Size Selection Buttons -----------------
    Size9Button.LoadAssets(btnUnhovered300, btnHovered300);
    Size9Button.LoadFonts(fontPath);
    Size9Button.SetText("9x9");

    Size13Button.LoadAssets(btnUnhovered300, btnHovered300);
    Size13Button.LoadFonts(fontPath);
    Size13Button.SetText("13x13");

    Size19Button.LoadAssets(btnUnhovered300, btnHovered300);
    Size19Button.LoadFonts(fontPath);
    Size19Button.SetText("19x19");

    BackFromSizeButton.LoadAssets(btnUnhovered300, btnHovered300);
    BackFromSizeButton.LoadFonts(fontPath);
    BackFromSizeButton.SetText("Back");

    Size9Button.SetPosition(startX, startY);
    Size13Button.SetPosition(startX, startY + spacing);
    Size19Button.SetPosition(startX, startY + spacing * 2.0f);
    BackFromSizeButton.SetPosition(startX, startY + spacing * 3.0f);

    // ----------------- Mode Selection Buttons -----------------
    PvPButton.LoadAssets(btnUnhovered300, btnHovered300);
    PvPButton.LoadFonts(fontPath);
    PvPButton.SetText("Player vs Player");

    PvEButton.LoadAssets(btnUnhovered300, btnHovered300);
    PvEButton.LoadFonts(fontPath);
    PvEButton.SetText("Player vs AI");

    BackFromModeButton.LoadAssets(btnUnhovered300, btnHovered300);
    BackFromModeButton.LoadFonts(fontPath);
    BackFromModeButton.SetText("Back");

    float modeStartY = 400.0f;
    float modeSpacing = texSize.second + 20.0f;
    PvPButton.SetPosition(startX, modeStartY);
    PvEButton.SetPosition(startX, modeStartY + modeSpacing);
    BackFromModeButton.SetPosition(startX, modeStartY + modeSpacing * 2.0f);

    // ----------------- AI Difficulty Buttons -----------------
    EasyButton.LoadAssets(btnUnhovered300, btnHovered300);
    EasyButton.LoadFonts(fontPath);
    EasyButton.SetText("Easy");

    MediumButton.LoadAssets(btnUnhovered300, btnHovered300);
    MediumButton.LoadFonts(fontPath);
    MediumButton.SetText("Medium");

    HardButton.LoadAssets(btnUnhovered300, btnHovered300);
    HardButton.LoadFonts(fontPath);
    HardButton.SetText("Hard");

    UltimateButton.LoadAssets(btnUnhovered300, btnHovered300);
    UltimateButton.LoadFonts(fontPath);
    UltimateButton.SetText("Ultimate");

    BackFromDiffButton.LoadAssets(btnUnhovered300, btnHovered300);
    BackFromDiffButton.LoadFonts(fontPath);
    BackFromDiffButton.SetText("Back");

    float diffStartY = 270.0f;
    EasyButton.SetPosition(startX, diffStartY);
    MediumButton.SetPosition(startX, diffStartY + spacing);
    HardButton.SetPosition(startX, diffStartY + spacing * 2.0f);
    UltimateButton.SetPosition(startX, diffStartY + spacing * 3.0f);
    BackFromDiffButton.SetPosition(startX, diffStartY + spacing * 4.0f);

    BackFromSettingButton.LoadAssets(btnUnhovered300, btnHovered300);
    BackFromSettingButton.LoadFonts(fontPath);
    BackFromSettingButton.SetText("Back");
    BackFromSettingButton.SetPosition((screenWidth - texSize.first) / 2.0f, 815.0f);

    PassButton.LoadAssets(btnUnhovered200, btnHovered200);
    PassButton.LoadFonts(fontPath);
    PassButton.SetText("Pass");

    std::pair<float, float> btn200Size = PassButton.GetSize();
    float col1X = 975.0f;
    float col2X = 1205.0f;
    float colCenterX = 940.0f + (500.0f - btn200Size.first) / 2.0f;
    float row1Y = 550.0f;
    float rowStep = btn200Size.second + 14.0f;
    float row2Y = row1Y + rowStep;
    float row3Y = row1Y + rowStep * 2.0f;
    float row4Y = row1Y + rowStep * 3.0f;

    PassButton.SetPosition(col1X, row1Y);

    ResignButton.LoadAssets(btnUnhovered200, btnHovered200);
    ResignButton.LoadFonts(fontPath);
    ResignButton.SetText("Resign");
    ResignButton.SetPosition(col2X, row1Y);

    UndoButton.LoadAssets(btnUnhovered200, btnHovered200);
    UndoButton.LoadFonts(fontPath);
    UndoButton.SetText("Undo");
    UndoButton.SetPosition(col1X, row2Y);

    RedoButton.LoadAssets(btnUnhovered200, btnHovered200);
    RedoButton.LoadFonts(fontPath);
    RedoButton.SetText("Redo");
    RedoButton.SetPosition(col2X, row2Y);

    SaveButton.LoadAssets(btnUnhovered200, btnHovered200);
    SaveButton.LoadFonts(fontPath);
    SaveButton.SetText("Save");
    SaveButton.SetPosition(col1X, row3Y);

    ResetButton.LoadAssets(btnUnhovered200, btnHovered200);
    ResetButton.LoadFonts(fontPath);
    ResetButton.SetText("Reset");
    ResetButton.SetPosition(col2X, row3Y);

    GameplaySettingButton.LoadAssets(btnUnhovered200, btnHovered200);
    GameplaySettingButton.LoadFonts(fontPath);
    GameplaySettingButton.SetText("Settings");
    GameplaySettingButton.SetPosition(col1X, row4Y);

    MainMenuButton.LoadAssets(btnUnhovered200, btnHovered200);
    MainMenuButton.LoadFonts(fontPath);
    MainMenuButton.SetText("Menu");
    MainMenuButton.SetPosition(col2X, row4Y);

    AcceptButton.LoadAssets(btnUnhovered200, btnHovered200);
    AcceptButton.LoadFonts(fontPath);
    AcceptButton.SetText("Accept");
    AcceptButton.SetPosition(col1X, row1Y);

    ResumeButton.LoadAssets(btnUnhovered200, btnHovered200);
    ResumeButton.LoadFonts(fontPath);
    ResumeButton.SetText("Resume");
    ResumeButton.SetPosition(col2X, row1Y);

    LoadSettings();
    LoadAudioAssets();
    currentScreen = MENU;
    returnScreen = MENU;
}

Game::~Game() {
    CancelPendingAI();
    UnloadAudioAssets();
    if (titleFont.texture.id != 0) {
        UnloadFont(titleFont);
    }
    if (textFont.texture.id != 0) {
        UnloadFont(textFont);
    }
}

void Game::LoadAudioAssets() {
    clickSound = LoadSound("assets/sounds/click.ogg");
    confirmationSound = LoadSound("assets/sounds/confirmation.ogg");
    endgameSound = LoadSound("assets/sounds/sou_endgame.wav");

    const char* stonePaths[] = {
        "assets/sounds/stone_place.wav",
        "assets/sounds/stone_place_1.wav",
        "assets/sounds/stone_place_2.wav",
        "assets/sounds/stone_place_3.wav",
        "assets/sounds/stone_place_4.wav"
    };
    for (const char* path : stonePaths) {
        Sound s = LoadSound(path);
        if (s.frameCount > 0) {
            stonePlaceSounds.push_back(s);
        }
    }

    const char* menuPaths[] = {
        "assets/sounds/sou_menu_1.wav",
        "assets/sounds/sou_menu_2.mp3"
    };
    for (const char* path : menuPaths) {
        Music m = LoadMusicStream(path);
        m.looping = true;
        menuMusics.push_back(m);
    }

    Button::SetClickSound(&clickSound);
    ApplyAudioVolumes();

    if (selectedMenuMusic >= 0 && selectedMenuMusic < static_cast<int>(menuMusics.size())) {
        if (menuMusics[selectedMenuMusic].frameCount > 0) {
            PlayMusicStream(menuMusics[selectedMenuMusic]);
        }
    }
}

void Game::ApplyAudioVolumes() {
    float bgmVol = static_cast<float>(musicVolume) / 100.0f;
    float sfxVol = static_cast<float>(sfxVolume) / 100.0f;

    for (Music& m : menuMusics) {
        if (m.frameCount > 0) {
            SetMusicVolume(m, bgmVol);
        }
    }

    if (clickSound.frameCount > 0) {
        SetSoundVolume(clickSound, sfxVol);
    }
    if (confirmationSound.frameCount > 0) {
        SetSoundVolume(confirmationSound, sfxVol);
    }
    if (endgameSound.frameCount > 0) {
        SetSoundVolume(endgameSound, sfxVol);
    }
    for (Sound& s : stonePlaceSounds) {
        if (s.frameCount > 0) {
            SetSoundVolume(s, sfxVol);
        }
    }
}

void Game::LoadSettings() {
    try {
        std::ifstream file("settings.json");
        if (!file.is_open()) return;

        nlohmann::json j = nlohmann::json::object();
        file >> j;

        if (j.contains("boardSkin") && j["boardSkin"].is_number_integer()) {
            int skin = j["boardSkin"].get<int>();
            if (skin >= 0 && skin <= 2) {
                board.SetBoardSkin(static_cast<BoardSkinType>(skin));
            }
        }
        if (j.contains("stoneSkin") && j["stoneSkin"].is_number_integer()) {
            int skin = j["stoneSkin"].get<int>();
            if (skin >= 0 && skin <= 2) {
                board.SetStoneSkin(static_cast<StoneSkinType>(skin));
            }
        }
        if (j.contains("musicVolume") && j["musicVolume"].is_number_integer()) {
            musicVolume = std::clamp(j["musicVolume"].get<int>(), 0, 100);
        }
        if (j.contains("sfxVolume") && j["sfxVolume"].is_number_integer()) {
            sfxVolume = std::clamp(j["sfxVolume"].get<int>(), 0, 100);
        }
        if (j.contains("selectedMusic") && j["selectedMusic"].is_number_integer()) {
            int track = j["selectedMusic"].get<int>();
            if (track >= 0 && track <= 2) {
                selectedMenuMusic = track;
            }
        }
    } catch (...) {
    }
}

void Game::SaveSettings() const {
    try {
        nlohmann::json j = {
            { "boardSkin", static_cast<int>(board.GetBoardSkin()) },
            { "stoneSkin", static_cast<int>(board.GetStoneSkin()) },
            { "musicVolume", musicVolume },
            { "sfxVolume", sfxVolume },
            { "selectedMusic", selectedMenuMusic }
        };
        std::ofstream file("settings.json");
        if (file.is_open()) {
            file << j.dump(4);
        }
    } catch (...) {
    }
}

void Game::UnloadAudioAssets() {
    Button::SetClickSound(nullptr);

    if (clickSound.frameCount > 0) {
        UnloadSound(clickSound);
    }
    if (confirmationSound.frameCount > 0) {
        UnloadSound(confirmationSound);
    }
    if (endgameSound.frameCount > 0) {
        UnloadSound(endgameSound);
    }
    for (Sound& s : stonePlaceSounds) {
        if (s.frameCount > 0) {
            UnloadSound(s);
        }
    }
    stonePlaceSounds.clear();

    for (Music& m : menuMusics) {
        if (m.frameCount > 0) {
            if (IsMusicStreamPlaying(m)) {
                StopMusicStream(m);
            }
            UnloadMusicStream(m);
        }
    }
    menuMusics.clear();
}

void Game::UpdateAudio() {
    bool shouldPlayBgm = (currentScreen != EXIT) && !bgmPausedForEndgame;

    for (int i = 0; i < static_cast<int>(menuMusics.size()); ++i) {
        if (menuMusics[i].frameCount == 0) continue;

        if (shouldPlayBgm && i == selectedMenuMusic) {
            if (!IsMusicStreamPlaying(menuMusics[i])) {
                PlayMusicStream(menuMusics[i]);
            }
            UpdateMusicStream(menuMusics[i]);
        } else {
            if (IsMusicStreamPlaying(menuMusics[i])) {
                StopMusicStream(menuMusics[i]);
            }
        }
    }
}

void Game::PlayMoveSounds(const Move& move, int prevCapturedTotal) {
    if (move.isPass) return;

    if (!stonePlaceSounds.empty()) {
        int idx = GetRandomValue(0, static_cast<int>(stonePlaceSounds.size()) - 1);
        PlaySound(stonePlaceSounds[idx]);
    }

    int newCapturedTotal = session.currentState.capturedByBlack + session.currentState.capturedByWhite;
    if (newCapturedTotal > prevCapturedTotal && confirmationSound.frameCount > 0) {
        PlaySound(confirmationSound);
    }
}

void Game::DrawPageTitle(const char* title) {
    if (title == nullptr || title[0] == '\0') return;

    float fontSize = 88.0f;
    float spacing = 3.0f;
    Font currentFont = (titleFont.texture.id != 0) ? titleFont : GetFontDefault();
    Vector2 textSize = MeasureTextEx(currentFont, title, fontSize, spacing);
    float titleX = std::round((GetScreenWidth() - textSize.x) / 2.0f);
    float titleY = 92.0f;

    DrawTextEx(currentFont, title, {titleX + 3.0f, titleY + 3.0f}, fontSize, spacing, Color{0, 0, 0, 210});
    DrawTextEx(currentFont, title, {titleX, titleY}, fontSize, spacing, WHITE);

    float lineWidth = std::min(textSize.x + 60.0f, 520.0f);
    float lineX = (GetScreenWidth() - lineWidth) / 2.0f;
    float lineY = titleY + textSize.y + 12.0f;
    DrawRectangleRounded({ lineX, lineY, lineWidth, 3.0f }, 1.0f, 4, Fade(GOLD, 0.75f));
}

// ======================= MENU =======================
void Game::UpdateMenu() {
    if (loadErrorExpireTime > 0.0 && GetTime() >= loadErrorExpireTime) {
        loadErrorExpireTime = 0.0;
        loadErrorMessage.clear();
    }

    Vector2 mousePos = GetMousePosition();
    if (ContinueButton.IsClicked(mousePos)) {
        if (hasActiveSession) {
            selectedBoardSize = static_cast<int>(session.currentState.board.size());
            board.SetBoardSize(selectedBoardSize);
            loadErrorMessage.clear();
            loadErrorExpireTime = 0.0;
            hasPendingPointlessWarning = false;
            aiThinkTimer = 0.0f;
            currentScreen = (session.mode == GameMode::PvE) ? PVE : PVP;
        } else if (loadGame("savegame.json", session)) {
            hasActiveSession = true;
            aiDifficulty = session.aiDifficulty;
            selectedBoardSize = static_cast<int>(session.currentState.board.size());
            board.SetBoardSize(selectedBoardSize);
            aiThinkTimer = 0.0f;
            hasPendingPointlessWarning = false;
            loadErrorMessage.clear();
            loadErrorExpireTime = 0.0;
            currentScreen = (session.mode == GameMode::PvE) ? PVE : PVP;
        } else {
            loadErrorMessage = "No valid savegame.json found!";
            loadErrorExpireTime = GetTime() + 3.5;
        }
    }
    else if (LoadButton.IsClicked(mousePos)) {
        std::string filePath = openSaveFileDialog();
        if (!filePath.empty()) {
            if (loadGame(filePath, session)) {
                hasActiveSession = true;
                aiDifficulty = session.aiDifficulty;
                selectedBoardSize = static_cast<int>(session.currentState.board.size());
                board.SetBoardSize(selectedBoardSize);
                aiThinkTimer = 0.0f;
                hasPendingPointlessWarning = false;
                loadErrorMessage.clear();
                loadErrorExpireTime = 0.0;
                currentScreen = (session.mode == GameMode::PvE) ? PVE : PVP;
            } else {
                loadErrorMessage = "Failed to load selected save file!";
                loadErrorExpireTime = GetTime() + 3.5;
            }
        }
    }
    else if (NewGameButton.IsClicked(mousePos)) {
        loadErrorMessage.clear();
        loadErrorExpireTime = 0.0;
        currentScreen = SIZE;
    }
    else if (SettingButton.IsClicked(mousePos)) {
        loadErrorMessage.clear();
        loadErrorExpireTime = 0.0;
        returnScreen = MENU;
        currentScreen = SETTING;
    }
    else if (ExitButton.IsClicked(mousePos)) {
        loadErrorMessage.clear();
        loadErrorExpireTime = 0.0;
        currentScreen = EXIT;
    }
}

void Game::DrawMenu() {
    background.Draw(true);
    logo.Draw(false);
    ContinueButton.Draw();
    LoadButton.Draw();
    NewGameButton.Draw();
    ExitButton.Draw();
    SettingButton.Draw();

    double remaining = loadErrorExpireTime - GetTime();
    if (remaining > 0.0 && !loadErrorMessage.empty()) {
        float alpha = std::min(1.0f, static_cast<float>(remaining) / 0.4f);
        float fontSize = 26.0f;
        float spacing = 1.5f;
        Vector2 msgSize = MeasureTextEx(textFont, loadErrorMessage.c_str(), fontSize, spacing);
        float boxW = std::max(460.0f, msgSize.x + 64.0f);
        float boxH = 48.0f;
        float boxX = std::round((GetScreenWidth() - boxW) / 2.0f);
        float boxY = 14.0f;

        DrawRectangleRounded({ boxX + 3.0f, boxY + 3.0f, boxW, boxH }, 0.2f, 12, Fade(BLACK, 0.45f * alpha));
        DrawRectangleRounded({ boxX, boxY, boxW, boxH }, 0.2f, 12, Fade(Color{ 42, 16, 16, 255 }, 0.94f * alpha));
        DrawRectangleRoundedLinesEx({ boxX, boxY, boxW, boxH }, 0.2f, 12, 2.0f, Fade(Color{ 255, 110, 80, 255 }, alpha));

        float msgX = std::round(boxX + (boxW - msgSize.x) / 2.0f);
        float msgY = std::round(boxY + (boxH - msgSize.y) / 2.0f);
        DrawTextEx(textFont, loadErrorMessage.c_str(), { msgX, msgY }, fontSize, spacing, Fade(Color{ 255, 230, 220, 255 }, alpha));
    }
}

// ======================= SELECT SIZE =======================
void Game::UpdateSelectSize() {
    Vector2 mousePos = GetMousePosition();

    if (Size9Button.IsClicked(mousePos)) {
        selectedBoardSize = 9;
        board.SetBoardSize(9);
        currentScreen = MODE;
    }
    else if (Size13Button.IsClicked(mousePos)) {
        selectedBoardSize = 13;
        board.SetBoardSize(13);
        currentScreen = MODE;
    }
    else if (Size19Button.IsClicked(mousePos)) {
        selectedBoardSize = 19;
        board.SetBoardSize(19);
        currentScreen = MODE;
    }
    else if (BackFromSizeButton.IsClicked(mousePos)) {
        currentScreen = MENU;
    }
}

void Game::DrawSelectSize() {
    background.Draw(true);
    DrawPageTitle("Board Size");
    Size9Button.Draw();
    Size13Button.Draw();
    Size19Button.Draw();
    BackFromSizeButton.Draw();
}

// ======================= SELECT MODE =======================
void Game::UpdateSelectMode() {
    Vector2 mousePos = GetMousePosition();

    if (PvPButton.IsClicked(mousePos)) {
        createInitialState(session.currentState, selectedBoardSize);
        initializePositionHistory(session);
        session.undoHistory.clear();
        session.redoHistory.clear();
        session.mode = GameMode::PvP;
        hasActiveSession = true;
        aiThinkTimer = 0.0f;
        hasPendingPointlessWarning = false;
        currentScreen = PVP;
    }
    else if (PvEButton.IsClicked(mousePos)) {
        currentScreen = DIFFICULTY;
    }
    else if (BackFromModeButton.IsClicked(mousePos)) {
        currentScreen = SIZE;
    }
}

void Game::DrawSelectMode() {
    background.Draw(true);
    DrawPageTitle("Game Mode");
    PvPButton.Draw();
    PvEButton.Draw();
    BackFromModeButton.Draw();
}

// ======================= SELECT DIFFICULTY =======================
void Game::UpdateSelectDifficulty() {
    Vector2 mousePos = GetMousePosition();

    if (EasyButton.IsClicked(mousePos)) {
        aiDifficulty = AIDifficulty::Easy;
        session.aiDifficulty = aiDifficulty;
        hasActiveSession = true;
        createInitialState(session.currentState, selectedBoardSize);
        initializePositionHistory(session);
        session.undoHistory.clear();
        session.redoHistory.clear();
        session.mode = GameMode::PvE;
        aiThinkTimer = 0.0f;
        hasPendingPointlessWarning = false;
        currentScreen = PVE;
    }
    else if (MediumButton.IsClicked(mousePos)) {
        aiDifficulty = AIDifficulty::Medium;
        session.aiDifficulty = aiDifficulty;
        hasActiveSession = true;
        createInitialState(session.currentState, selectedBoardSize);
        initializePositionHistory(session);
        session.undoHistory.clear();
        session.redoHistory.clear();
        session.mode = GameMode::PvE;
        aiThinkTimer = 0.0f;
        hasPendingPointlessWarning = false;
        currentScreen = PVE;
    }
    else if (HardButton.IsClicked(mousePos)) {
        aiDifficulty = AIDifficulty::Hard;
        session.aiDifficulty = aiDifficulty;
        hasActiveSession = true;
        createInitialState(session.currentState, selectedBoardSize);
        initializePositionHistory(session);
        session.undoHistory.clear();
        session.redoHistory.clear();
        session.mode = GameMode::PvE;
        aiThinkTimer = 0.0f;
        hasPendingPointlessWarning = false;
        currentScreen = PVE;
    }
    else if (UltimateButton.IsClicked(mousePos)) {
        aiDifficulty = AIDifficulty::Ultimate;
        session.aiDifficulty = aiDifficulty;
        hasActiveSession = true;
        createInitialState(session.currentState, selectedBoardSize);
        initializePositionHistory(session);
        session.undoHistory.clear();
        session.redoHistory.clear();
        session.mode = GameMode::PvE;
        aiThinkTimer = 0.0f;
        hasPendingPointlessWarning = false;
        currentScreen = PVE;
    }
    else if (BackFromDiffButton.IsClicked(mousePos)) {
        currentScreen = MODE;
    }
}

void Game::DrawSelectDifficulty() {
    background.Draw(true);
    DrawPageTitle("AI Difficulty");
    EasyButton.Draw();
    MediumButton.Draw();
    HardButton.Draw();
    UltimateButton.Draw();
    BackFromDiffButton.Draw();
}

// ======================= SKINS CUSTOMIZATION =======================
struct BoardSkinOption {
    BoardSkinType type;
    const char* name;
    Rectangle rect;
};

struct StoneSkinOption {
    StoneSkinType type;
    const char* name;
    Vector2 center;
    float radius;
};

struct MenuMusicOption {
    int index;
    const char* name;
    Rectangle rect;
};

static constexpr BoardSkinOption kBoardSkinOptions[3] = {
    { BoardSkinType::ClassicWood, "Classic Wood", { 120.0f, 282.0f, 140.0f, 140.0f } },
    { BoardSkinType::Hardwood,    "Hardwood",     { 320.0f, 282.0f, 140.0f, 140.0f } },
    { BoardSkinType::DarkWood,    "Dark Wood",    { 520.0f, 282.0f, 140.0f, 140.0f } }
};

static constexpr StoneSkinOption kStoneSkinOptions[3] = {
    { StoneSkinType::Classic,     "Classic 3D",   { 910.0f, 352.0f }, 65.0f },
    { StoneSkinType::FlatMinimal, "Glossy Stone", { 1110.0f, 352.0f }, 65.0f },
    { StoneSkinType::PureSolid,   "Pure Solid",   { 1310.0f, 352.0f }, 65.0f }
};

static constexpr MenuMusicOption kMenuMusicOptions[3] = {
    { 0, "Track 1", { 812.5f, 612.0f, 175.0f, 58.0f } },
    { 1, "Track 2", { 1012.5f, 612.0f, 175.0f, 58.0f } },
    { 2, "Off",     { 1212.5f, 612.0f, 175.0f, 58.0f } }
};

static constexpr Rectangle kMusicSliderTrack = { 110.0f, 594.0f, 580.0f, 12.0f };
static constexpr Rectangle kMusicSliderHitArea = { 96.0f, 574.0f, 608.0f, 52.0f };
static constexpr Rectangle kSfxSliderTrack = { 110.0f, 694.0f, 580.0f, 12.0f };
static constexpr Rectangle kSfxSliderHitArea = { 96.0f, 674.0f, 608.0f, 52.0f };

void Game::UpdateSetting() {
    Vector2 mousePos = GetMousePosition();

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        for (const auto& opt : kBoardSkinOptions) {
            if (CheckCollisionPointRec(mousePos, opt.rect)) {
                board.SetBoardSkin(opt.type);
                if (clickSound.frameCount > 0) PlaySound(clickSound);
                SaveSettings();
                break;
            }
        }

        for (const auto& opt : kStoneSkinOptions) {
            if (CheckCollisionPointCircle(mousePos, opt.center, opt.radius)) {
                board.SetStoneSkin(opt.type);
                if (clickSound.frameCount > 0) PlaySound(clickSound);
                SaveSettings();
                break;
            }
        }

        for (const auto& opt : kMenuMusicOptions) {
            if (CheckCollisionPointRec(mousePos, opt.rect)) {
                selectedMenuMusic = opt.index;
                if (clickSound.frameCount > 0) PlaySound(clickSound);
                SaveSettings();
                break;
            }
        }

        if (CheckCollisionPointRec(mousePos, kMusicSliderHitArea)) {
            draggingSlider = 1;
        } else if (CheckCollisionPointRec(mousePos, kSfxSliderHitArea)) {
            draggingSlider = 2;
        }
    }

    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && draggingSlider != 0) {
        draggingSlider = 0;
        SaveSettings();
    }

    if (draggingSlider != 0 && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        const Rectangle& track = (draggingSlider == 1) ? kMusicSliderTrack : kSfxSliderTrack;
        float t = std::clamp((mousePos.x - track.x) / track.width, 0.0f, 1.0f);
        int value = static_cast<int>(std::round(t * 100.0f));
        if (draggingSlider == 1) {
            musicVolume = value;
        } else {
            sfxVolume = value;
        }
        ApplyAudioVolumes();
    }

    if (BackFromSettingButton.IsClicked(mousePos)) {
        draggingSlider = 0;
        SaveSettings();
        currentScreen = returnScreen;
    }
}

void Game::DrawSetting() {
    background.Draw(true);
    DrawPageTitle("Settings");

    DrawRectangleRounded({ 60.0f, 205.0f, 660.0f, 290.0f }, 0.05f, 12, Color{ 14, 16, 22, 175 });
    DrawRectangleRoundedLinesEx({ 60.0f, 205.0f, 660.0f, 290.0f }, 0.05f, 12, 1.5f, Fade(GOLD, 0.28f));

    DrawRectangleRounded({ 780.0f, 205.0f, 660.0f, 290.0f }, 0.05f, 12, Color{ 14, 16, 22, 175 });
    DrawRectangleRoundedLinesEx({ 780.0f, 205.0f, 660.0f, 290.0f }, 0.05f, 12, 1.5f, Fade(GOLD, 0.28f));

    Vector2 tSize1 = MeasureTextEx(textFont, "Board Skins", 36.0f, 2.0f);
    DrawTextEx(textFont, "Board Skins", {390.0f - tSize1.x / 2.0f, 224.0f}, 36.0f, 2.0f, GOLD);

    Vector2 tSize2 = MeasureTextEx(textFont, "Stone Skins", 36.0f, 2.0f);
    DrawTextEx(textFont, "Stone Skins", {1110.0f - tSize2.x / 2.0f, 224.0f}, 36.0f, 2.0f, GOLD);

    Vector2 mousePos = GetMousePosition();

    for (const auto& opt : kBoardSkinOptions) {
        Rectangle r = opt.rect;
        bool isHovered = CheckCollisionPointRec(mousePos, r);
        bool isSelected = (board.GetBoardSkin() == opt.type);

        DrawRectangleRounded({ r.x + 3.0f, r.y + 3.0f, r.width, r.height }, 0.08f, 8, Fade(BLACK, 0.5f));

        Texture2D tex = board.GetBoardTexture(opt.type);
        if (tex.id != 0) {
            Rectangle src = { 0.0f, 0.0f, static_cast<float>(tex.width), static_cast<float>(tex.height) };
            DrawTexturePro(tex, src, r, {0, 0}, 0.0f, WHITE);
        }

        float step = r.width / 5.0f;
        for (int line = 1; line < 5; line++) {
            DrawLineV({ r.x + line * step, r.y + step }, { r.x + line * step, r.y + r.height - step }, Fade(BLACK, 0.5f));
            DrawLineV({ r.x + step, r.y + line * step }, { r.x + r.width - step, r.y + line * step }, Fade(BLACK, 0.5f));
        }

        if (isSelected) {
            DrawRectangleLinesEx({ r.x - 5.0f, r.y - 5.0f, r.width + 10.0f, r.height + 10.0f }, 3.5f, GREEN);
            DrawRectangleLinesEx({ r.x - 1.0f, r.y - 1.0f, r.width + 2.0f, r.height + 2.0f }, 1.5f, WHITE);
        } else if (isHovered) {
            DrawRectangleLinesEx({ r.x - 4.0f, r.y - 4.0f, r.width + 8.0f, r.height + 8.0f }, 3.0f, Fade(YELLOW, 0.7f));
        } else {
            DrawRectangleLinesEx(r, 2.0f, Fade(WHITE, 0.3f));
        }

        Vector2 nameSize = MeasureTextEx(textFont, opt.name, 24.0f, 1.5f);
        DrawTextEx(textFont, opt.name, { r.x + (r.width - nameSize.x) / 2.0f, 444.0f }, 24.0f, 1.5f, isSelected ? GREEN : RAYWHITE);
    }

    for (const auto& opt : kStoneSkinOptions) {
        Vector2 c = opt.center;
        float radius = opt.radius;
        bool isHovered = CheckCollisionPointCircle(mousePos, c, radius);
        bool isSelected = (board.GetStoneSkin() == opt.type);

        DrawCircleV(c, radius, Fade(BLACK, 0.4f));

        if (opt.type == StoneSkinType::PureSolid) {
            DrawCircleV({ c.x - 21.0f, c.y }, 29.0f, Color{15, 15, 15, 255});
            DrawCircleLinesV({ c.x - 21.0f, c.y }, 29.0f, Color{70, 70, 70, 255});

            DrawCircleV({ c.x + 21.0f, c.y }, 29.0f, Color{245, 245, 245, 255});
            DrawCircleLinesV({ c.x + 21.0f, c.y }, 29.0f, Color{180, 180, 180, 255});
        } else {
            Texture2D bTex = board.GetBlackStoneTexture(opt.type, 9);
            Texture2D wTex = board.GetWhiteStoneTexture(opt.type, 9);

            if (bTex.id != 0) {
                DrawTexturePro(bTex, { 0, 0, (float)bTex.width, (float)bTex.height }, { c.x - 49.0f, c.y - 29.0f, 58.0f, 58.0f }, {0, 0}, 0.0f, WHITE);
            }
            if (wTex.id != 0) {
                DrawTexturePro(wTex, { 0, 0, (float)wTex.width, (float)wTex.height }, { c.x - 9.0f, c.y - 29.0f, 58.0f, 58.0f }, {0, 0}, 0.0f, WHITE);
            }
        }

        if (isSelected) {
            DrawCircleLinesV(c, radius + 6.0f, GREEN);
            DrawCircleLinesV(c, radius + 7.0f, GREEN);
            DrawCircleLinesV(c, radius + 8.0f, GREEN);
            DrawCircleLinesV(c, radius, WHITE);
        } else if (isHovered) {
            DrawCircleLinesV(c, radius + 4.0f, Fade(YELLOW, 0.7f));
            DrawCircleLinesV(c, radius + 5.0f, Fade(YELLOW, 0.7f));
        } else {
            DrawCircleLinesV(c, radius, Fade(WHITE, 0.3f));
        }

        Vector2 nameSize = MeasureTextEx(textFont, opt.name, 24.0f, 1.5f);
        DrawTextEx(textFont, opt.name, { c.x - nameSize.x / 2.0f, 444.0f }, 24.0f, 1.5f, isSelected ? GREEN : RAYWHITE);
    }

    // Bottom row: Audio & Music card
    DrawRectangleRounded({ 60.0f, 515.0f, 1380.0f, 245.0f }, 0.05f, 12, Color{ 14, 16, 22, 175 });
    DrawRectangleRoundedLinesEx({ 60.0f, 515.0f, 1380.0f, 245.0f }, 0.05f, 12, 1.5f, Fade(GOLD, 0.28f));
    DrawLineEx({ 750.0f, 540.0f }, { 750.0f, 735.0f }, 1.5f, Fade(WHITE, 0.16f));

    // Left: Music Volume & SFX Volume Sliders (0 - 100)
    auto drawVolumeSlider = [&](const char* label, int value, float labelY, const Rectangle& track, const Rectangle& hitArea, bool activeDrag) {
        DrawTextEx(textFont, label, { track.x, labelY }, 28.0f, 1.5f, GOLD);
        std::string valStr = std::to_string(value) + "%";
        Vector2 valSize = MeasureTextEx(textFont, valStr.c_str(), 28.0f, 1.5f);
        DrawTextEx(textFont, valStr.c_str(), { track.x + track.width - valSize.x, labelY }, 28.0f, 1.5f, RAYWHITE);

        float fillWidth = track.width * (static_cast<float>(value) / 100.0f);
        Vector2 knobPos = { track.x + fillWidth, track.y + track.height / 2.0f };

        DrawRectangleRounded(track, 1.0f, 8, Color{ 45, 50, 62, 255 });
        if (fillWidth > 0.0f) {
            DrawRectangleRounded({ track.x, track.y, fillWidth, track.height }, 1.0f, 8, GOLD);
        }

        bool hovered = CheckCollisionPointRec(mousePos, hitArea) || activeDrag;
        DrawCircleV(knobPos, hovered ? 15.0f : 13.0f, WHITE);
        DrawCircleLinesV(knobPos, hovered ? 15.0f : 13.0f, GOLD);
    };

    drawVolumeSlider("Music Volume", musicVolume, 546.0f, kMusicSliderTrack, kMusicSliderHitArea, draggingSlider == 1);
    drawVolumeSlider("SFX Volume", sfxVolume, 646.0f, kSfxSliderTrack, kSfxSliderHitArea, draggingSlider == 2);

    // Right: Background Music Selector
    Vector2 musicTitleSize = MeasureTextEx(textFont, "Background Music", 32.0f, 1.5f);
    DrawTextEx(textFont, "Background Music", { 1100.0f - musicTitleSize.x / 2.0f, 548.0f }, 32.0f, 1.5f, GOLD);

    for (const auto& opt : kMenuMusicOptions) {
        bool isSelected = (selectedMenuMusic == opt.index);
        bool isHovered = CheckCollisionPointRec(mousePos, opt.rect);

        Color fillCol = isSelected ? Fade(GREEN, 0.22f) : (isHovered ? Fade(WHITE, 0.12f) : Color{ 28, 32, 42, 220 });
        Color borderCol = isSelected ? GREEN : (isHovered ? Fade(YELLOW, 0.8f) : Fade(WHITE, 0.3f));

        DrawRectangleRounded(opt.rect, 0.25f, 10, fillCol);
        DrawRectangleRoundedLinesEx(opt.rect, 0.25f, 10, isSelected ? 2.5f : 1.5f, borderCol);

        Vector2 labelSize = MeasureTextEx(textFont, opt.name, 26.0f, 1.5f);
        DrawTextEx(
            textFont,
            opt.name,
            { std::round(opt.rect.x + (opt.rect.width - labelSize.x) / 2.0f),
              std::round(opt.rect.y + (opt.rect.height - labelSize.y) / 2.0f) },
            26.0f,
            1.5f,
            isSelected ? GREEN : RAYWHITE
        );
    }

    BackFromSettingButton.Draw();
}

// ======================= AI TURN HANDLER =======================
void Game::CancelPendingAI() {
    if (aiFuture.valid()) {
        aiCancelRequested.store(true);
        aiFuture.wait();
        aiCancelRequested.store(false);
        try {
            aiFuture.get();
        } catch (...) {
        }
    }
    aiThinking = false;
    aiThinkTimer = 0.0f;
}

void Game::HandleAITurn() {
    if (session.currentState.phase != GamePhase::Playing) return;
    if (session.currentState.sideToMove != Stone::White) return;

    if (aiThinking) {
        if (!aiFuture.valid()) {
            aiThinking = false;
            return;
        }
        if (aiFuture.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready) {
            return;
        }

        Move aiMove{ true, {0, 0} };
        try {
            aiMove = aiFuture.get();
        } catch (const std::exception& exception) {
            TraceLog(LOG_ERROR, "AI move selection failed: %s", exception.what());
        } catch (...) {
            TraceLog(LOG_ERROR, "AI move selection failed with an unknown exception.");
        }

        aiThinking = false;
        aiThinkTimer = 0.0f;
        int prevCapturedTotal = session.currentState.capturedByBlack + session.currentState.capturedByWhite;
        if (tryPlayMove(session, aiMove)) {
            PlayMoveSounds(aiMove, prevCapturedTotal);
        }
        return;
    }

    aiThinkTimer += GetFrameTime();
    if (aiThinkTimer < 0.4f) {
        return;
    }

    aiThinkTimer = 0.0f;
    aiThinking = true;

    SessionSnapshot stateCopy = session.currentState;
    PositionHistory historyCopy = session.positionHistory;
    AIDifficulty difficulty = aiDifficulty;

    aiCancelRequested.store(false);
    aiFuture = std::async(std::launch::async, [stateCopy, historyCopy, difficulty, cancelRequested = &aiCancelRequested]() -> Move {
        if (difficulty == AIDifficulty::Easy) {
            return chooseEasyMove(stateCopy, historyCopy);
        } else if (difficulty == AIDifficulty::Medium) {
            return chooseMediumMove(stateCopy, Stone::White, historyCopy);
        } else if (difficulty == AIDifficulty::Hard) {
            return chooseHardMove(stateCopy, Stone::White, historyCopy, cancelRequested);
        } else if (difficulty == AIDifficulty::Ultimate) {
            return chooseUltimateMove(stateCopy, Stone::White, historyCopy, cancelRequested);
        }
        return Move{ true, {0, 0} };
    });
}

void Game::UpdateTerritoty() {
    if (session.currentState.phase != GamePhase::Scoring) return;

    int bSize = static_cast<int>(session.currentState.board.size());
    if (session.currentState.territoryProposal.size() != static_cast<size_t>(bSize)) {
        if (session.currentState.deadStones.size() != session.currentState.board.size()) {
            session.currentState.deadStones = generateDeadStoneProposal(session.currentState);
        }
        session.currentState.territoryProposal = generateTerritoryProposal(session.currentState);
    }
}

void Game::DrawTerritoty() {
    bool isAcceptedFinished = (session.currentState.phase == GamePhase::Finished &&
                               session.currentState.blackAcceptedScore &&
                               session.currentState.whiteAcceptedScore);
    if (session.currentState.phase != GamePhase::Scoring && !isAcceptedFinished) return;
    int bSize = static_cast<int>(session.currentState.board.size());
    if (session.currentState.territoryProposal.size() != static_cast<size_t>(bSize)) return;

    float cell_size = board.GetCellSize();
    float markerSize = (cell_size > 0) ? (cell_size * 0.35f) : 14.0f;
    float halfSize = markerSize / 2.0f;

    for (int col = 0; col < bSize; col++) {
        for (int row = 0; row < bSize; row++) {
            TerritoryOwner owner = session.currentState.territoryProposal[col][row];
            if (owner != TerritoryOwner::White && owner != TerritoryOwner::Black) continue;

            Vector2 pixelPos = board.GetPixelPosition(col, row);
            int px = static_cast<int>(pixelPos.x - halfSize);
            int py = static_cast<int>(pixelPos.y - halfSize);
            int ps = static_cast<int>(markerSize);

            if (owner == TerritoryOwner::Black) {
                DrawRectangle(px, py, ps, ps, Color{ 15, 15, 15, 230 });
                DrawRectangleLines(px, py, ps, ps, Color{ 160, 160, 160, 200 });
            } else {
                DrawRectangle(px, py, ps, ps, Color{ 245, 245, 245, 230 });
                DrawRectangleLines(px, py, ps, ps, Color{ 50, 50, 50, 200 });
            }
        }
    }
}

void Game::UpdateDeadGroup() {
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        Vector2 MousePos = GetMousePosition();
        int bSize = static_cast<int>(session.currentState.board.size());
        Point position = board.GetCellIndex(MousePos, bSize);
        toggleDeadGroups(session.currentState, position);
    }
}

void Game::DrawDeadGroup() {

}

// ======================= GAMEPLAY =======================
void Game::UpdateGameplay() {
    Vector2 mousePos = GetMousePosition();

    if (session.currentState.phase == GamePhase::Scoring) {
        if (AcceptButton.IsClicked(mousePos)) {
            reviewScore(session.currentState, session.currentState.sideToMove, true);
            bgmPausedForEndgame = true;
            if (endgameSound.frameCount > 0) {
                PlaySound(endgameSound);
            }
        }
        else if (ResumeButton.IsClicked(mousePos)) {
            reviewScore(session.currentState, session.currentState.sideToMove, false);
            aiThinkTimer = 0.0f;
            hasPendingPointlessWarning = false;
        }
        return;
    }

    if (MainMenuButton.IsClicked(mousePos)) {
        CancelPendingAI();
        hasPendingPointlessWarning = false;
        bgmPausedForEndgame = false;
        if (endgameSound.frameCount > 0 && IsSoundPlaying(endgameSound)) {
            StopSound(endgameSound);
        }
        currentScreen = MENU;
        return;
    }
    else if (GameplaySettingButton.IsClicked(mousePos)) {
        CancelPendingAI();
        hasPendingPointlessWarning = false;
        returnScreen = currentScreen;
        currentScreen = SETTING;
        return;
    }
    else if (SaveButton.IsClicked(mousePos)) {
        saveGame("savegame.json", session);
        return;
    }
    else if (ResetButton.IsClicked(mousePos)) {
        CancelPendingAI();
        resetSession(session, selectedBoardSize);
        board.SetBoardSize(selectedBoardSize);
        hasPendingPointlessWarning = false;
        bgmPausedForEndgame = false;
        if (endgameSound.frameCount > 0 && IsSoundPlaying(endgameSound)) {
            StopSound(endgameSound);
        }
        return;
    }

    if (session.currentState.phase != GamePhase::Playing) {
        return;
    }

    if (currentScreen == PVE && session.currentState.sideToMove == Stone::White) {
        HandleAITurn();
        return; 
    }

    if (PassButton.IsClicked(mousePos)) {
        Move passMove;
        passMove.isPass = true;
        tryPlayMove(session, passMove);
        aiThinkTimer = 0.0f;
        hasPendingPointlessWarning = false;
        return;
    }
    else if (UndoButton.IsClicked(mousePos)) {
        size_t count = (session.mode == GameMode::PvE) ? 2 : 1;
        undoMoves(session, count);
        aiThinkTimer = 0.0f;
        hasPendingPointlessWarning = false;
        return;
    }
    else if (RedoButton.IsClicked(mousePos)) {
        size_t count = (session.mode == GameMode::PvE) ? 2 : 1;
        redoMoves(session, count);
        aiThinkTimer = 0.0f;
        hasPendingPointlessWarning = false;
        return;
    }
    else if (ResignButton.IsClicked(mousePos)) {
        session.currentState.phase = GamePhase::Finished;
        hasPendingPointlessWarning = false;
        return;
    }

    int boardSize = static_cast<int>(session.currentState.board.size());
    if (boardSize <= 0) return;

    Point cell = board.GetCellIndex(mousePos, boardSize);

    if (cell.col != std::numeric_limits<std::size_t>::max() &&
        cell.row != std::numeric_limits<std::size_t>::max() &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        bool confirmedSameCell = hasPendingPointlessWarning &&
                                 pendingWarningCell.col == cell.col &&
                                 pendingWarningCell.row == cell.row;

        if (!confirmedSameCell && shouldWarnAboutPointlessMove(session, cell)) {
            hasPendingPointlessWarning = true;
            pendingWarningCell = cell;
            return;
        }

        hasPendingPointlessWarning = false;
        Move currentMove{ false, cell };
        int prevCapturedTotal = session.currentState.capturedByBlack + session.currentState.capturedByWhite;
        if (tryPlayMove(session, currentMove)) {
            aiThinkTimer = 0.0f;
            PlayMoveSounds(currentMove, prevCapturedTotal);
        }
    }
}

void Game::DrawGameplay() {
    background.Draw(true);

    bool isAcceptedFinished = (session.currentState.phase == GamePhase::Finished &&
                               session.currentState.blackAcceptedScore &&
                               session.currentState.whiteAcceptedScore);
    if (session.currentState.phase == GamePhase::Scoring || isAcceptedFinished) {
        board.Draw(session.currentState.board, session.currentState.deadStones);
    } else {
        board.Draw(session.currentState.board);
    }
    Stone lastColor = Stone::Empty;
    if (session.currentState.sideToMove == Stone::Black) lastColor = Stone::White;
    else if (session.currentState.sideToMove == Stone::White) lastColor = Stone::Black;
    board.DrawLastPlayed(session.currentState.lastMove, lastColor);
    board.DrawCapturedMarkers(session.currentState.previousBoard, session.currentState.board);

    int boardSize = static_cast<int>(session.currentState.board.size());
    bool isPlayerTurn = (currentScreen == PVP) || (currentScreen == PVE && session.currentState.sideToMove == Stone::Black);
    if (boardSize > 0 && session.currentState.phase == GamePhase::Playing && isPlayerTurn) {
        Point cell = board.GetCellIndex(GetMousePosition(), boardSize);
        if (cell.col != std::numeric_limits<std::size_t>::max() &&
            cell.row != std::numeric_limits<std::size_t>::max() &&
            session.currentState.board[cell.col][cell.row] == Stone::Empty &&
            isLegalMove(session, cell)) {
            board.DrawGhostStone(cell, session.currentState.sideToMove);
        }
        if (hasPendingPointlessWarning) {
            Vector2 warnPos = board.GetPixelPosition(pendingWarningCell);
            float cellSize = board.GetCellSize();
            float ringRadius = (cellSize > 0.0f) ? (cellSize * 0.45f) : 16.0f;
            DrawCircleLines(static_cast<int>(warnPos.x), static_cast<int>(warnPos.y), ringRadius, ORANGE);
            DrawCircleLines(static_cast<int>(warnPos.x), static_cast<int>(warnPos.y), ringRadius + 1.5f, ORANGE);
        }
    }

    const float panelX = 940.0f;
    const float panelY = 100.0f;
    const float panelW = 500.0f;
    const float panelH = 430.0f;
    const float panelCenterX = panelX + panelW / 2.0f;
    const float contentX = panelX + 35.0f;

    auto drawCenteredInPanel = [&](const char* text, float y, float fontSize, float spacing, Color color) {
        Vector2 sz = MeasureTextEx(textFont, text, fontSize, spacing);
        DrawTextEx(textFont, text, { std::round(panelCenterX - sz.x / 2.0f), y }, fontSize, spacing, color);
    };

    DrawRectangleRounded({panelX + 4.0f, panelY + 4.0f, panelW, panelH}, 0.06f, 16, Fade(BLACK, 0.35f));
    DrawRectangleRounded({panelX, panelY, panelW, panelH}, 0.06f, 16, Color{14, 16, 22, 195});
    DrawRectangleRoundedLinesEx({panelX, panelY, panelW, panelH}, 0.06f, 16, 1.5f, Fade(GOLD, 0.35f));

    std::string modeTitle = (session.mode == GameMode::PvE) ? "Player vs AI" : "Player vs Player";
    if (session.mode == GameMode::PvE) {
        if (aiDifficulty == AIDifficulty::Easy) modeTitle += " (Easy)";
        else if (aiDifficulty == AIDifficulty::Medium) modeTitle += " (Med)";
        else if (aiDifficulty == AIDifficulty::Hard) modeTitle += " (Hard)";
        else if (aiDifficulty == AIDifficulty::Ultimate) modeTitle += " (Ult)";
    }
    drawCenteredInPanel(modeTitle.c_str(), 125.0f, 34.0f, 2.0f, GOLD);
    DrawLineEx({panelX + 30.0f, 175.0f}, {panelX + panelW - 30.0f, 175.0f}, 1.5f, Fade(WHITE, 0.18f));

    if (session.currentState.phase == GamePhase::Playing) {
        std::string turnText;
        if (currentScreen == PVE && session.currentState.sideToMove == Stone::White) {
            turnText = "Turn: AI Thinking...";
        } else {
            turnText = (session.currentState.sideToMove == Stone::Black) ? "Turn: Black" : "Turn: White";
        }
        DrawTextEx(textFont, turnText.c_str(), {contentX, 200.0f}, 30.0f, 2.0f, WHITE);

        Color stoneColor = (session.currentState.sideToMove == Stone::Black) ? Color{20, 20, 20, 255} : Color{245, 245, 245, 255};
        DrawCircle(static_cast<int>(panelX + panelW - 55.0f), 216, 18, stoneColor);
        DrawCircleLines(static_cast<int>(panelX + panelW - 55.0f), 216, 18, (session.currentState.sideToMove == Stone::Black) ? Fade(WHITE, 0.7f) : Fade(BLACK, 0.7f));

        std::string capturedBlack = (currentScreen == PVE)
            ? "Black (Player) captured: " + std::to_string(session.currentState.capturedByBlack)
            : "Black captured: " + std::to_string(session.currentState.capturedByBlack);
        std::string capturedWhite = (currentScreen == PVE)
            ? "White (AI) captured: " + std::to_string(session.currentState.capturedByWhite)
            : "White captured: " + std::to_string(session.currentState.capturedByWhite);

        DrawCircle(static_cast<int>(contentX + 10.0f), 278, 10, Color{20, 20, 20, 255});
        DrawCircleLines(static_cast<int>(contentX + 10.0f), 278, 10, Fade(WHITE, 0.6f));
        DrawTextEx(textFont, capturedBlack.c_str(), {contentX + 32.0f, 265.0f}, 25.0f, 1.5f, RAYWHITE);

        DrawCircle(static_cast<int>(contentX + 10.0f), 328, 10, Color{245, 245, 245, 255});
        DrawCircleLines(static_cast<int>(contentX + 10.0f), 328, 10, Fade(BLACK, 0.6f));
        DrawTextEx(textFont, capturedWhite.c_str(), {contentX + 32.0f, 315.0f}, 25.0f, 1.5f, RAYWHITE);

        std::string passInfo = "Consecutive passes: " + std::to_string(session.currentState.consecutivePasses) + " / 2";
        DrawTextEx(textFont, passInfo.c_str(), {contentX, 372.0f}, 23.0f, 1.5f, LIGHTGRAY);

        if (hasPendingPointlessWarning) {
            Rectangle warnBox = { contentX - 5.0f, 420.0f, panelW - 60.0f, 84.0f };
            DrawRectangleRounded(warnBox, 0.14f, 8, Fade(ORANGE, 0.14f));
            DrawRectangleRoundedLinesEx(warnBox, 0.14f, 8, 1.5f, Fade(ORANGE, 0.7f));
            drawCenteredInPanel("Warning: Useless move!", 432.0f, 24.0f, 1.5f, ORANGE);
            drawCenteredInPanel("Click the same spot again to play.", 466.0f, 20.0f, 1.2f, YELLOW);
        }
    } else if (session.currentState.phase == GamePhase::Scoring) {
        SessionSnapshot scoringState = session.currentState;
        if (scoringState.deadStones.size() != scoringState.board.size()) {
            scoringState.deadStones = generateDeadStoneProposal(scoringState);
        }
        if (scoringState.territoryProposal.empty()) {
            scoringState.territoryProposal = generateTerritoryProposal(scoringState);
        }

        Score score{0.0, kKomi};
        try {
            score = calculateAreaScore(scoringState, kKomi);
        } catch (...) {
        }

        std::ostringstream ssB, ssW;
        ssB << std::fixed << std::setprecision(1) << score.black;
        ssW << std::fixed << std::setprecision(1) << score.white;

        drawCenteredInPanel("DEAD STONE REVIEW", 198.0f, 28.0f, 2.0f, GOLD);

        std::string blackScoreStr = "Black: " + ssB.str() + " pts";
        std::string whiteScoreStr = "White: " + ssW.str() + " pts (Komi 7.5)";
        DrawTextEx(textFont, blackScoreStr.c_str(), {contentX, 255.0f}, 26.0f, 1.5f, RAYWHITE);
        DrawTextEx(textFont, whiteScoreStr.c_str(), {contentX, 300.0f}, 26.0f, 1.5f, RAYWHITE);
        DrawTextEx(textFont, "Click stone groups to toggle dead.", {contentX, 365.0f}, 22.0f, 1.2f, LIGHTGRAY);
        DrawTextEx(textFont, "Accept to finish or Resume to play.", {contentX, 405.0f}, 22.0f, 1.2f, LIGHTGRAY);
    } else {
        if (!isAcceptedFinished) {
            Stone resigner = session.currentState.sideToMove;
            std::string winStr = (resigner == Stone::Black) ? "White wins by Resignation!" : "Black wins by Resignation!";
            drawCenteredInPanel("RESIGNATION", 250.0f, 34.0f, 2.0f, GOLD);
            drawCenteredInPanel(winStr.c_str(), 335.0f, 28.0f, 1.5f, GREEN);
        } else {
            SessionSnapshot scoringState = session.currentState;
            if (scoringState.deadStones.size() != scoringState.board.size()) {
                scoringState.deadStones = generateDeadStoneProposal(scoringState);
            }
            if (scoringState.territoryProposal.empty()) {
                scoringState.territoryProposal = generateTerritoryProposal(scoringState);
            }

            Score score{0.0, kKomi};
            try {
                score = calculateAreaScore(scoringState, kKomi);
            } catch (...) {
            }

            std::ostringstream ssB, ssW;
            ssB << std::fixed << std::setprecision(1) << score.black;
            ssW << std::fixed << std::setprecision(1) << score.white;

            drawCenteredInPanel("FINAL SCORE", 212.0f, 32.0f, 2.0f, GOLD);

            std::string blackScoreStr = "Black: " + ssB.str() + " pts";
            std::string whiteScoreStr = "White: " + ssW.str() + " pts (Komi 7.5)";
            drawCenteredInPanel(blackScoreStr.c_str(), 280.0f, 27.0f, 1.5f, RAYWHITE);
            drawCenteredInPanel(whiteScoreStr.c_str(), 328.0f, 27.0f, 1.5f, RAYWHITE);

            if (score.black > score.white) {
                std::ostringstream diff;
                diff << std::fixed << std::setprecision(1) << (score.black - score.white);
                std::string winStr = "Winner: Black by " + diff.str() + " pts!";
                drawCenteredInPanel(winStr.c_str(), 412.0f, 28.0f, 1.5f, GREEN);
            } else {
                std::ostringstream diff;
                diff << std::fixed << std::setprecision(1) << (score.white - score.black);
                std::string winStr = "Winner: White by " + diff.str() + " pts!";
                drawCenteredInPanel(winStr.c_str(), 412.0f, 28.0f, 1.5f, GREEN);
            }
        }
    }

    if (session.currentState.phase == GamePhase::Scoring) {
        AcceptButton.Draw();
        ResumeButton.Draw();
    } else {
        PassButton.Draw();
        ResignButton.Draw();
        UndoButton.Draw(); 
        RedoButton.Draw();
        SaveButton.Draw();
        ResetButton.Draw();
        GameplaySettingButton.Draw();
        MainMenuButton.Draw();
    }
}

// ======================= MAIN LOOP =======================
void Game::Draw(){
    switch (currentScreen)
    {
    case MENU:
        DrawMenu();
        break;
    case SIZE:
        DrawSelectSize();
        break;
    case MODE:
        DrawSelectMode();
        break;
    case DIFFICULTY:
        DrawSelectDifficulty();
        break;
    case SETTING:
        DrawSetting();
        break;
    case PVP:
    case PVE:
        DrawGameplay();
        DrawTerritoty();
        break;
    case EXIT:
        break;
    default:
        break;
    }
}

void Game::Update(){
    UpdateAudio();
    switch (currentScreen)
    {
    case MENU:
        UpdateMenu();
        break;
    case SIZE:
        UpdateSelectSize();
        break;
    case MODE:
        UpdateSelectMode();
        break;
    case DIFFICULTY:
        UpdateSelectDifficulty();
        break;
    case SETTING:
        UpdateSetting();
        break;
    case PVP:
    case PVE:
        UpdateGameplay();
        UpdateTerritoty();
        UpdateDeadGroup();
        break;
    case EXIT:
        break;
    default:
        break;
    }
}
