#include "board.h"
#include <algorithm>
#include <cmath> 
#include <limits>
#include <string>

Board::Board() {
    x = 80;
    y = 100;
    margin = 0;
    cell_size = 0;
    currentBoardSize = 19;
}

Board::~Board() {
    UnloadAssets(); 
}

void Board::LoadAllAssets() {
    if (isLoaded) return;

    // Board skins
    boardTextures.push_back(LoadTexture("assets/board/Board_800.png"));           // ClassicWood = 0
    boardTextures.push_back(LoadTexture("assets/board/Hardwood_board_800.png"));  // Hardwood = 1
    boardTextures.push_back(LoadTexture("assets/board/wood_800.png"));            // DarkWood = 2

    std::vector<Texture2D> bClassic = {
        LoadTexture("assets/stones/b_40.png"),
        LoadTexture("assets/stones/b_50.png"),
        LoadTexture("assets/stones/b_70.png")
    };
    std::vector<Texture2D> wClassic = {
        LoadTexture("assets/stones/w_40.png"),
        LoadTexture("assets/stones/w_50.png"),
        LoadTexture("assets/stones/w_70.png")
    };
    blackStoneTextures.push_back(bClassic);
    whiteStoneTextures.push_back(wClassic);

    std::vector<Texture2D> bFlat = {
        LoadTexture("assets/stones/b_2_40.png"),
        LoadTexture("assets/stones/b_2_50.png"),
        LoadTexture("assets/stones/b_2_70.png")
    };
    std::vector<Texture2D> wFlat = {
        LoadTexture("assets/stones/w_2_40.png"),
        LoadTexture("assets/stones/w_2_50.png"),
        LoadTexture("assets/stones/w_2_70.png")
    };
    blackStoneTextures.push_back(bFlat);
    whiteStoneTextures.push_back(wFlat);

    isLoaded = true;
    coordFont = LoadFontEx("assets/Font/NotoSerif-Bold.ttf", 48, 0, 0);
    if (coordFont.texture.id != 0) {
        SetTextureFilter(coordFont.texture, TEXTURE_FILTER_BILINEAR);
    }
}

void Board::UnloadAssets() {
    if (!isLoaded) return;

    if (coordFont.texture.id != 0) {
        UnloadFont(coordFont);
        coordFont = {};
    }

    for (auto& tex : boardTextures) {
        if (tex.id != 0) UnloadTexture(tex);
    }
    boardTextures.clear();

    for (auto& skinVec : blackStoneTextures) {
        for (auto& tex : skinVec) {
            if (tex.id != 0) UnloadTexture(tex);
        }
    }
    blackStoneTextures.clear();

    for (auto& skinVec : whiteStoneTextures) {
        for (auto& tex : skinVec) {
            if (tex.id != 0) UnloadTexture(tex);
        }
    }
    whiteStoneTextures.clear();

    isLoaded = false;
}

int Board::GetSizeIndex(int boardSize) const {
    if (boardSize <= 0) boardSize = currentBoardSize;
    if (boardSize <= 9) return 2;  
    if (boardSize <= 13) return 1;
    return 0;                      
}

Texture2D Board::GetBoardTexture(BoardSkinType skin) const {
    size_t idx = static_cast<size_t>(skin);
    if (idx < boardTextures.size()) {
        return boardTextures[idx];
    }
    return { 0 };
}

Texture2D Board::GetBlackStoneTexture(StoneSkinType skin, int boardSize) const {
    size_t sIdx = static_cast<size_t>(skin);
    if (sIdx < blackStoneTextures.size()) {
        size_t szIdx = static_cast<size_t>(GetSizeIndex(boardSize));
        if (szIdx < blackStoneTextures[sIdx].size()) {
            return blackStoneTextures[sIdx][szIdx];
        }
    }
    return { 0 };
}

Texture2D Board::GetWhiteStoneTexture(StoneSkinType skin, int boardSize) const {
    size_t sIdx = static_cast<size_t>(skin);
    if (sIdx < whiteStoneTextures.size()) {
        size_t szIdx = static_cast<size_t>(GetSizeIndex(boardSize));
        if (szIdx < whiteStoneTextures[sIdx].size()) {
            return whiteStoneTextures[sIdx][szIdx];
        }
    }
    return { 0 };
}

void Board::Draw(int sz) {
    if (!isLoaded) return;

    currentBoardSize = sz;
    Texture2D texBoard = GetBoardTexture(currentBoardSkin);
    if (texBoard.id == 0) return;

    const float boardW = static_cast<float>(texBoard.width);
    const float boardH = static_cast<float>(texBoard.height);
    const float framePad = 14.0f;
    Rectangle frameRect = {
        static_cast<float>(x) - framePad,
        static_cast<float>(y) - framePad,
        boardW + framePad * 2.0f,
        boardH + framePad * 2.0f
    };

    DrawRectangleRounded({ frameRect.x + 8.0f, frameRect.y + 10.0f, frameRect.width, frameRect.height }, 0.035f, 16, Fade(BLACK, 0.52f));
    DrawRectangleRounded(frameRect, 0.035f, 16, Color{ 48, 30, 18, 255 });
    DrawRectangleRoundedLinesEx(frameRect, 0.035f, 16, 2.0f, Fade(Color{ 212, 175, 110, 255 }, 0.45f));

    DrawTexture(texBoard, x, y, WHITE);
    DrawRectangleLinesEx({ static_cast<float>(x), static_cast<float>(y), boardW, boardH }, 2.0f, Fade(Color{ 25, 15, 8, 255 }, 0.75f));

    cell_size = boardH / static_cast<float>(sz + 1);
    margin = cell_size;

    const Color lineColor = Color{ 25, 20, 15, 235 };
    const float gridStartX = static_cast<float>(x) + margin;
    const float gridEndX = static_cast<float>(x) + boardW - margin;
    const float gridStartY = static_cast<float>(y) + margin;
    const float gridEndY = static_cast<float>(y) + boardH - margin;

    for (int i = 0; i < sz; i++) {
        float thickness = (i == 0 || i == sz - 1) ? 2.2f : 1.2f;
        float posX = gridStartX + i * cell_size;
        float posY = gridStartY + i * cell_size;
        DrawLineEx({ posX, gridStartY }, { posX, gridEndY }, thickness, lineColor);
        DrawLineEx({ gridStartX, posY }, { gridEndX, posY }, thickness, lineColor);
    }

    std::vector<std::pair<int, int>> starPoints;
    if (sz == 9) {
        starPoints = { {2, 2}, {6, 2}, {4, 4}, {2, 6}, {6, 6} };
    } else if (sz == 13) {
        starPoints = { {3, 3}, {9, 3}, {6, 6}, {3, 9}, {9, 9} };
    } else if (sz == 19) {
        const int coords[3] = { 3, 9, 15 };
        for (int c : coords) {
            for (int r : coords) {
                starPoints.emplace_back(c, r);
            }
        }
    }

    float starRadius = std::max(4.0f, cell_size * 0.13f);
    for (const auto& pt : starPoints) {
        DrawCircleV(GetPixelPosition(pt.first, pt.second), starRadius, Color{ 20, 15, 10, 255 });
    }

    static const char* kColLetters = "ABCDEFGHJKLMNOPQRST";
    Font font = (coordFont.texture.id != 0) ? coordFont : GetFontDefault();
    float fontSize = std::clamp(cell_size * 0.42f, 15.0f, 24.0f);
    float spacing = 1.0f;
    Color coordColor = (currentBoardSkin == BoardSkinType::DarkWood)
        ? Color{ 240, 225, 200, 230 }
        : Color{ 35, 22, 12, 230 };

    float topCoordCenterY = static_cast<float>(y) + margin * 0.28f;
    float bottomCoordCenterY = static_cast<float>(y) + boardH - margin * 0.28f;
    float leftCoordCenterX = static_cast<float>(x) + margin * 0.28f;
    float rightCoordCenterX = static_cast<float>(x) + boardW - margin * 0.28f;

    for (int i = 0; i < sz; i++) {
        if (i < 19) {
            char colBuf[2] = { kColLetters[i], '\0' };
            Vector2 szCol = MeasureTextEx(font, colBuf, fontSize, spacing);
            float cx = std::round(gridStartX + i * cell_size - szCol.x / 2.0f);
            DrawTextEx(font, colBuf, { cx, std::round(topCoordCenterY - szCol.y / 2.0f) }, fontSize, spacing, coordColor);
            DrawTextEx(font, colBuf, { cx, std::round(bottomCoordCenterY - szCol.y / 2.0f) }, fontSize, spacing, coordColor);
        }

        std::string rowStr = std::to_string(sz - i);
        Vector2 szRow = MeasureTextEx(font, rowStr.c_str(), fontSize, spacing);
        float ry = std::round(gridStartY + i * cell_size - szRow.y / 2.0f);
        DrawTextEx(font, rowStr.c_str(), { std::round(leftCoordCenterX - szRow.x / 2.0f), ry }, fontSize, spacing, coordColor);
        DrawTextEx(font, rowStr.c_str(), { std::round(rightCoordCenterX - szRow.x / 2.0f), ry }, fontSize, spacing, coordColor);
    }
}

void Board::Draw(const std::vector<std::vector<Stone>>& grid, const std::vector<std::vector<bool>>& deadStones) {
    Draw(static_cast<int>(grid.size())); 

    if (!isLoaded) return;

    bool hasDeadStones = !deadStones.empty() && (deadStones.size() == grid.size());
    int cols = static_cast<int>(grid.size());
    for (int c = 0; c < cols; c++) {
        int rows = static_cast<int>(grid[c].size());
        for (int r = 0; r < rows; r++) {
            bool isDead = hasDeadStones && (r < static_cast<int>(deadStones[c].size())) && deadStones[c][r];
            DrawStone(c, r, grid[c][r], isDead);
        }
    }
}

void Board::Draw(const SessionSnapshot& state) {
    if (state.phase == GamePhase::Scoring) {
        Draw(state.board, state.deadStones);
    } else {
        Draw(state.board);
    }
}

void Board::DrawStone(Point pos, Stone player, bool isDead) {
    DrawStone(static_cast<int>(pos.col), static_cast<int>(pos.row), player, isDead);
}

void Board::DrawStone(int col, int row, Stone player, bool isDead) {
    if (player == Stone::Empty || !isLoaded) return;

    Vector2 pixelPos = GetPixelPosition(col, row);

    if (currentStoneSkin == StoneSkinType::PureSolid) {
        float radius = (cell_size > 0) ? (cell_size * 0.46f) : 18.0f;
        if (player == Stone::Black) {
            Color fill = isDead ? Color{15, 15, 15, 80} : Color{15, 15, 15, 255};
            Color line = isDead ? Color{70, 70, 70, 110} : Color{70, 70, 70, 255};
            DrawCircle(static_cast<int>(pixelPos.x), static_cast<int>(pixelPos.y), radius, fill);
            DrawCircleLines(static_cast<int>(pixelPos.x), static_cast<int>(pixelPos.y), radius, line);
        } else if (player == Stone::White) {
            Color fill = isDead ? Color{245, 245, 245, 80} : Color{245, 245, 245, 255};
            Color line = isDead ? Color{180, 180, 180, 110} : Color{180, 180, 180, 255};
            DrawCircle(static_cast<int>(pixelPos.x), static_cast<int>(pixelPos.y), radius, fill);
            DrawCircleLines(static_cast<int>(pixelPos.x), static_cast<int>(pixelPos.y), radius, line);
        }
        return;
    }

    Texture2D texBlackStone = GetBlackStoneTexture(currentStoneSkin, currentBoardSize);
    Texture2D texWhiteStone = GetWhiteStoneTexture(currentStoneSkin, currentBoardSize);
    Color tint = isDead ? Fade(WHITE, 0.35f) : WHITE;

    if (player == Stone::Black && texBlackStone.id != 0) {
        float stoneHalfSize = texBlackStone.width / 2.0f;
        DrawTexture(
            texBlackStone,
            static_cast<int>(pixelPos.x - stoneHalfSize),
            static_cast<int>(pixelPos.y - stoneHalfSize),
            tint
        );
    } else if (player == Stone::White && texWhiteStone.id != 0) {
        float stoneHalfSize = texWhiteStone.width / 2.0f;
        DrawTexture(
            texWhiteStone,
            static_cast<int>(pixelPos.x - stoneHalfSize),
            static_cast<int>(pixelPos.y - stoneHalfSize),
            tint
        );
    }
}

void Board::DrawGhostStone(Point pos, Stone player) {
    DrawGhostStone(static_cast<int>(pos.col), static_cast<int>(pos.row), player);
}

void Board::DrawGhostStone(int col, int row, Stone player) {
    if (player == Stone::Empty || !isLoaded) return;

    Vector2 pixelPos = GetPixelPosition(col, row);
    Color ghostColor = (player == Stone::Black) ? BLACK : WHITE;

    float radius = (cell_size > 0) ? (cell_size * 0.46f) : 16.0f;
    DrawCircle(
        static_cast<int>(pixelPos.x),
        static_cast<int>(pixelPos.y),
        radius,
        Fade(ghostColor, 0.45f)
    );
}

void Board::DrawLastPlayed(Move lastMove, Stone player) {
    if (lastMove.isPass) return;
    Point pos = lastMove.position;
    DrawLastPlayed(static_cast<int>(pos.col), static_cast<int>(pos.row), player);
}

void Board::DrawLastPlayed(int col, int row, Stone player) {
    if (player == Stone::Empty || !isLoaded) return;

    Vector2 pixelPos = GetPixelPosition(col, row);
    Color markerColor = (player == Stone::Black) ? Color{240, 240, 240, 235} : Color{25, 25, 25, 235};
    float outerRadius = (cell_size > 0) ? (cell_size * 0.22f) : 8.5f;
    float thickness = std::max(2.0f, outerRadius * 0.24f);

    DrawRing(pixelPos, outerRadius - thickness, outerRadius, 0.0f, 360.0f, 64, markerColor);
}

void Board::DrawCapturedMarkers(const BoardGrid& previousBoard, const BoardGrid& currentBoard) {
    if (!isLoaded || previousBoard.empty() || previousBoard.size() != currentBoard.size()) {
        return;
    }

    float markerSize = (cell_size > 0) ? (cell_size * 0.6f) : 20.0f;
    float halfSize = markerSize / 2.0f;

    for (std::size_t col = 0; col < previousBoard.size(); ++col) {
        if (previousBoard[col].size() != currentBoard[col].size()) {
            continue;
        }
        for (std::size_t row = 0; row < previousBoard[col].size(); ++row) {
            if (previousBoard[col][row] != Stone::Empty && currentBoard[col][row] == Stone::Empty) {
                Vector2 pixelPos = GetPixelPosition(static_cast<int>(col), static_cast<int>(row));
                Color borderColor = (previousBoard[col][row] == Stone::White) ? BLACK : WHITE;
                Rectangle rect = {
                    pixelPos.x - halfSize,
                    pixelPos.y - halfSize,
                    markerSize,
                    markerSize
                };
                DrawRectangleLinesEx(rect, 2.0f, borderColor);
            }
        }
    }
}

Point Board::GetCellIndex(Vector2 mousePos, int boardSize) {
    const std::size_t invalidCoordinate = std::numeric_limits<std::size_t>::max();
    if (cell_size <= 0) return {invalidCoordinate, invalidCoordinate};

    int col = static_cast<int>(std::round((mousePos.x - margin - x) / cell_size));
    int row = static_cast<int>(std::round((mousePos.y - margin - y) / cell_size));

    if (col < 0 || col >= boardSize || row < 0 || row >= boardSize) {
        return {invalidCoordinate, invalidCoordinate};
    }

    return {static_cast<std::size_t>(col), static_cast<std::size_t>(row)}; 
}

float Board::GetCellSize() {
    return cell_size;
}

Vector2 Board::GetPixelPosition(Point pos) {
    return GetPixelPosition(static_cast<int>(pos.col), static_cast<int>(pos.row));
}

Vector2 Board::GetPixelPosition(int col, int row) {
    float pixelX = x + margin + col * cell_size;
    float pixelY = y + margin + row * cell_size;

    return {pixelX, pixelY};
}
