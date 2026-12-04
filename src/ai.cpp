#include "ai.h"
#include "game_engine.h"
#include <random>
#include <stdexcept>
#include <cstddef>
#include <algorithm>
#include <utility>
#include <limits>
#include <chrono>
#include <climits>
#include <cmath>
#include <cstdint>
#include <thread>
#include <tuple>
#include <unordered_set>

bool isCancelled(const std::atomic<bool>* cancelRequested) {
    return cancelRequested != nullptr && cancelRequested->load(std::memory_order_relaxed);
}

Move chooseEasyMove(const SessionSnapshot& state, const PositionHistory& positionHistory) {
    if (state.positionHistorySize == 0 ||
        state.positionHistorySize > positionHistory.size()) {
        throw std::invalid_argument("Invalid position history.");
    }
    if (state.phase != GamePhase::Playing) {
        throw std::invalid_argument("Cannot choose a move when the game is not in the Playing phase.");
    }

    if (state.consecutivePasses == 1) {
        SessionSnapshot tempState = state;
        if (tryPass(tempState)) {
            if (evaluatePosition(tempState, state.sideToMove) >= 0) {
                return {true, {0, 0}}; // Pass move
            }
        }
    }

    std::vector<Move> allLegalMoves;
    std::vector<Move> usefulMoves;
    GameSession tempSession;
    tempSession.currentState = state;
    tempSession.positionHistory = positionHistory;
    for (std::size_t col = 0; col < state.board.size(); ++col) {
        for (std::size_t row = 0; row < state.board[col].size(); ++row) {
            Point position{col, row};
            if (state.board[col][row] == Stone::Empty) {
                SessionSnapshot tempState = state;
                if (tryPlayStone(tempState, position)) {
                    bool isRepeatedPosition = false;
                    for (std::size_t i = 0; i < state.positionHistorySize; ++i) {
                        if (tempState.board == positionHistory[i]) {
                            isRepeatedPosition = true;
                            break;
                        }
                    }
                    if (!isRepeatedPosition) {
                        allLegalMoves.push_back({false, position});
                        if (!shouldWarnAboutPointlessMove(tempSession, position)) {
                            usefulMoves.push_back({false, position});
                        }
                    }
                }
            }
        }
    }

    if (allLegalMoves.empty()) {
        return {true, {0, 0}}; // Pass move
    }

    if (!usefulMoves.empty()) {
        static std::mt19937 rng(std::random_device{}());
        std::uniform_int_distribution<std::size_t> dist(0, usefulMoves.size() - 1);
        return usefulMoves[dist(rng)];
    }

    static std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<std::size_t> dist(0, allLegalMoves.size() - 1);
    return allLegalMoves[dist(rng)];
}

// AI-assisted (W09): see AI02. Influence-map territory estimation, group health
// (atari / 2-liberty danger / liberties), and early-game line efficiency.
int evaluatePosition(const SessionSnapshot& state, Stone aiColor) {
    if (aiColor != Stone::Black && aiColor != Stone::White) {
        throw std::invalid_argument("AI color must be either Black or White.");
    }
    if (state.phase == GamePhase::Scoring || state.phase == GamePhase::Finished) {
        Score areaScore = calculateAreaScore(state, kKomi);
        double aiScore = (aiColor == Stone::Black ? areaScore.black : areaScore.white);
        double opponentScore = (aiColor == Stone::Black ? areaScore.white : areaScore.black);
        return static_cast<int>(std::round((aiScore - opponentScore) * 10.0));
    }

    const int n = static_cast<int>(state.board.size());
    if (n <= 0 || n > 19) {
        return 0;
    }
    const Stone opponentColor = (aiColor == Stone::Black) ? Stone::White : Stone::Black;
    const int dx[4] = { -1, 1, 0, 0 };
    const int dy[4] = { 0, 0, -1, 1 };

    // 1. Base stone count + komi + influence map initialization
    double inf[19][19];
    double nextInf[19][19];
    int aiStones = 0;
    int oppStones = 0;
    for (int c = 0; c < n; ++c) {
        for (int r = 0; r < n; ++r) {
            const Stone s = state.board[c][r];
            if (s == aiColor) {
                ++aiStones;
                inf[c][r] = 100.0;
            } else if (s == opponentColor) {
                ++oppStones;
                inf[c][r] = -100.0;
            } else {
                inf[c][r] = 0.0;
            }
        }
    }

    const int totalStones = aiStones + oppStones;
    const bool earlyGame = totalStones < (n * n) / 3;
    double score = static_cast<double>(aiStones - oppStones) +
                   (aiColor == Stone::White ? kKomi : -kKomi);

    // 2. 3-pass influence diffusion: stones radiate territory to nearby empty points.
    //    3rd/4th-line stones radiate in all 4 directions; 1st-line edge stones waste radiation.
    for (int pass = 0; pass < 3; ++pass) {
        for (int c = 0; c < n; ++c) {
            for (int r = 0; r < n; ++r) {
                if (state.board[c][r] != Stone::Empty) {
                    nextInf[c][r] = inf[c][r];
                    continue;
                }
                double sum = 0.0;
                for (int d = 0; d < 4; ++d) {
                    const int nc = c + dx[d];
                    const int nr = r + dy[d];
                    if (nc >= 0 && nc < n && nr >= 0 && nr < n) {
                        sum += inf[nc][nr];
                    }
                }
                nextInf[c][r] = 0.5 * inf[c][r] + 0.125 * sum;
            }
        }
        for (int c = 0; c < n; ++c) {
            for (int r = 0; r < n; ++r) {
                inf[c][r] = nextInf[c][r];
            }
        }
    }

    for (int c = 0; c < n; ++c) {
        for (int r = 0; r < n; ++r) {
            if (state.board[c][r] != Stone::Empty) {
                continue;
            }
            const double v = inf[c][r];
            if (v > 45.0) {
                score += 1.0;
            } else if (v > 20.0) {
                score += 0.65;
            } else if (v < -45.0) {
                score -= 1.0;
            } else if (v < -20.0) {
                score -= 0.65;
            }
        }
    }

    // 3. Group health (atari, 2-liberty danger, liberty count) & line efficiency
    bool visited[19][19] = {};
    int libStamp[19][19] = {};
    int stamp = 0;
    Point stack[361];

    for (int c = 0; c < n; ++c) {
        for (int r = 0; r < n; ++r) {
            const Stone stone = state.board[c][r];
            if (stone == Stone::Empty || visited[c][r]) {
                continue;
            }

            ++stamp;
            int top = 0;
            stack[top++] = { static_cast<std::size_t>(c), static_cast<std::size_t>(r) };
            visited[c][r] = true;
            int groupSize = 0;
            int liberties = 0;

            while (top > 0) {
                const Point cur = stack[--top];
                ++groupSize;
                for (int d = 0; d < 4; ++d) {
                    const int nc = static_cast<int>(cur.col) + dx[d];
                    const int nr = static_cast<int>(cur.row) + dy[d];
                    if (nc < 0 || nc >= n || nr < 0 || nr >= n) {
                        continue;
                    }
                    const Stone nb = state.board[nc][nr];
                    if (nb == Stone::Empty) {
                        if (libStamp[nc][nr] != stamp) {
                            libStamp[nc][nr] = stamp;
                            ++liberties;
                        }
                    } else if (nb == stone && !visited[nc][nr]) {
                        visited[nc][nr] = true;
                        stack[top++] = { static_cast<std::size_t>(nc), static_cast<std::size_t>(nr) };
                    }
                }
            }

            const double sign = (stone == aiColor) ? 1.0 : -1.0;
            if (liberties == 1) {
                // Big penalty for own group in atari; big bonus for opponent group in atari
                score -= sign * (3.5 * groupSize + 2.0);
            } else if (liberties == 2) {
                score -= sign * (0.9 * groupSize);
            } else {
                score += sign * 0.25 * std::min(liberties, 8);
            }
        }
    }

    // Penalize crawling on the 1st line during early/mid-game
    if (earlyGame) {
        for (int c = 0; c < n; ++c) {
            for (int r = 0; r < n; ++r) {
                const Stone s = state.board[c][r];
                if (s == Stone::Empty) {
                    continue;
                }
                const int edgeDist = std::min({ c, r, n - 1 - c, n - 1 - r });
                if (edgeDist == 0) {
                    score += (s == aiColor ? -0.6 : 0.6);
                } else if (n >= 13 && (edgeDist == 2 || edgeDist == 3)) {
                    score += (s == aiColor ? 0.25 : -0.25);
                } else if (n == 9 && edgeDist == 2) {
                    score += (s == aiColor ? 0.25 : -0.25);
                }
            }
        }
    }

    return static_cast<int>(std::round(score * 10.0));
}

namespace {
    bool containsPosition(const PositionHistory& positionHistory, const BoardGrid& board) {
        return std::find(positionHistory.begin(), positionHistory.end(), board) != positionHistory.end();
    }

    // AI-assisted (W09): see AI02. Fast opening key points, own-eye filter, and
    // two-pass candidate generation with precomputed group liberties.
    bool isOpeningKeyPoint(int c, int r, int n) {
        if (n == 19) {
            return (c == 3 || c == 9 || c == 15) && (r == 3 || r == 9 || r == 15);
        }
        if (n == 13) {
            return (c == 3 || c == 6 || c == 9) && (r == 3 || r == 6 || r == 9);
        }
        if (n == 9) {
            return (c == 2 || c == 4 || c == 6) && (r == 2 || r == 4 || r == 6);
        }
        return c == n / 2 && r == n / 2;
    }

    bool isOwnEyePoint(const BoardGrid& board, int c, int r, Stone color) {
        const int n = static_cast<int>(board.size());
        const Stone enemy = (color == Stone::Black) ? Stone::White : Stone::Black;
        const int dx[4] = { -1, 1, 0, 0 };
        const int dy[4] = { 0, 0, -1, 1 };
        for (int d = 0; d < 4; ++d) {
            const int nc = c + dx[d];
            const int nr = r + dy[d];
            if (nc >= 0 && nc < n && nr >= 0 && nr < n) {
                if (board[nc][nr] != color) {
                    return false;
                }
            }
        }
        int enemyDiags = 0;
        int offBoardDiags = 0;
        for (int dc = -1; dc <= 1; dc += 2) {
            for (int dr = -1; dr <= 1; dr += 2) {
                const int nc = c + dc;
                const int nr = r + dr;
                if (nc < 0 || nc >= n || nr < 0 || nr >= n) {
                    ++offBoardDiags;
                } else if (board[nc][nr] == enemy) {
                    ++enemyDiags;
                }
            }
        }
        return offBoardDiags > 0 ? enemyDiags == 0 : enemyDiags <= 1;
    }

    std::vector<Move> generateCandidateMoves(const SessionSnapshot& state, Stone aiColor, bool maximizingPlayer, const PositionHistory& positionHistory, const std::chrono::steady_clock::time_point* deadline = nullptr, bool* timeOut = nullptr, const std::atomic<bool>* cancelRequested = nullptr) {
        if (aiColor != Stone::Black && aiColor != Stone::White) {
            throw std::invalid_argument("AI color must be either Black or White.");
        }
        if (state.phase != GamePhase::Playing) {
            throw std::invalid_argument("Cannot generate moves when the game is not in the Playing phase.");
        }

        const int n = static_cast<int>(state.board.size());
        const Stone me = state.sideToMove;
        const Stone enemy = (me == Stone::Black) ? Stone::White : Stone::Black;
        const int dx[4] = { -1, 1, 0, 0 };
        const int dy[4] = { 0, 0, -1, 1 };

        // Pass 0: Precompute each stone's group size and liberty count in one O(N^2) sweep.
        int groupLibs[19][19] = {};
        int groupSz[19][19] = {};
        bool visited[19][19] = {};
        int libStamp[19][19] = {};
        int stamp = 0;
        Point stack[361];
        Point groupCells[361];
        int totalStones = 0;

        for (int c = 0; c < n; ++c) {
            for (int r = 0; r < n; ++r) {
                const Stone s = state.board[c][r];
                if (s == Stone::Empty) {
                    continue;
                }
                ++totalStones;
                if (visited[c][r]) {
                    continue;
                }
                ++stamp;
                int top = 0;
                int gCount = 0;
                int libs = 0;
                stack[top++] = { static_cast<std::size_t>(c), static_cast<std::size_t>(r) };
                visited[c][r] = true;
                while (top > 0) {
                    const Point cur = stack[--top];
                    groupCells[gCount++] = cur;
                    for (int d = 0; d < 4; ++d) {
                        const int nc = static_cast<int>(cur.col) + dx[d];
                        const int nr = static_cast<int>(cur.row) + dy[d];
                        if (nc < 0 || nc >= n || nr < 0 || nr >= n) {
                            continue;
                        }
                        const Stone nb = state.board[nc][nr];
                        if (nb == Stone::Empty) {
                            if (libStamp[nc][nr] != stamp) {
                                libStamp[nc][nr] = stamp;
                                ++libs;
                            }
                        } else if (nb == s && !visited[nc][nr]) {
                            visited[nc][nr] = true;
                            stack[top++] = { static_cast<std::size_t>(nc), static_cast<std::size_t>(nr) };
                        }
                    }
                }
                for (int i = 0; i < gCount; ++i) {
                    groupLibs[groupCells[i].col][groupCells[i].row] = libs;
                    groupSz[groupCells[i].col][groupCells[i].row] = gCount;
                }
            }
        }

        const bool earlyGame = totalStones < (n * n) / 3;

        // Pass 1: Fast read-only filter + local tactical/positional heuristic (no board copies).
        struct PreCandidate {
            Point pos;
            int localScore;
            bool urgent;
        };
        std::vector<PreCandidate> preCandidates;
        preCandidates.reserve(n * n);

        for (int c = 0; c < n; ++c) {
            for (int r = 0; r < n; ++r) {
                if (state.board[c][r] != Stone::Empty) {
                    continue;
                }
                if (isOwnEyePoint(state.board, c, r, me)) {
                    continue;
                }

                // Check proximity to existing stones (within Chebyshev distance 2)
                bool nearStone = false;
                if (totalStones > 0) {
                    const int cMin = std::max(0, c - 2);
                    const int cMax = std::min(n - 1, c + 2);
                    const int rMin = std::max(0, r - 2);
                    const int rMax = std::min(n - 1, r + 2);
                    for (int cc = cMin; cc <= cMax && !nearStone; ++cc) {
                        for (int rr = rMin; rr <= rMax; ++rr) {
                            if (state.board[cc][rr] != Stone::Empty) {
                                nearStone = true;
                                break;
                            }
                        }
                    }
                }

                const bool keyPoint = isOpeningKeyPoint(c, r, n);
                if (totalStones > 0 && !nearStone && !keyPoint) {
                    continue;
                }
                if (totalStones == 0 && !keyPoint) {
                    continue;
                }

                int localScore = 0;
                bool urgent = false;
                int adjEnemy = 0;
                int adjFriendly = 0;
                for (int d = 0; d < 4; ++d) {
                    const int nc = c + dx[d];
                    const int nr = r + dy[d];
                    if (nc < 0 || nc >= n || nr < 0 || nr >= n) {
                        continue;
                    }
                    const Stone nb = state.board[nc][nr];
                    if (nb == enemy) {
                        ++adjEnemy;
                        if (groupLibs[nc][nr] == 1) {
                            localScore += 220 + 25 * groupSz[nc][nr];
                            urgent = true;
                        } else if (groupLibs[nc][nr] == 2) {
                            localScore += 85 + 10 * groupSz[nc][nr];
                            urgent = true;
                        }
                    } else if (nb == me) {
                        ++adjFriendly;
                        if (groupLibs[nc][nr] == 1) {
                            localScore += 180 + 20 * groupSz[nc][nr];
                            urgent = true;
                        }
                    }
                }

                if (!state.lastMove.isPass) {
                    const int dist = std::max(
                        std::abs(c - static_cast<int>(state.lastMove.position.col)),
                        std::abs(r - static_cast<int>(state.lastMove.position.row)));
                    if (dist == 1) {
                        localScore += 36;
                    } else if (dist == 2) {
                        localScore += 18;
                    }
                }

                if (adjEnemy > 0) localScore += 14;
                if (adjFriendly > 0) localScore += 10;

                const int edgeDist = std::min({ c, r, n - 1 - c, n - 1 - r });
                if (edgeDist == 0 && !urgent) {
                    localScore -= earlyGame ? 45 : 18;
                } else if (edgeDist == 1 && !urgent && earlyGame && n >= 13) {
                    localScore -= 12;
                } else if ((n >= 13 && (edgeDist == 2 || edgeDist == 3)) || (n == 9 && edgeDist == 2)) {
                    localScore += earlyGame ? 18 : 6;
                }
                if (keyPoint && earlyGame) {
                    localScore += 22;
                }

                preCandidates.push_back({ { static_cast<std::size_t>(c), static_cast<std::size_t>(r) }, localScore, urgent });
            }
        }

        static std::mt19937 rng(std::random_device{}());
        std::shuffle(preCandidates.begin(), preCandidates.end(), rng);
        std::stable_sort(preCandidates.begin(), preCandidates.end(), [](const PreCandidate& a, const PreCandidate& b) {
            if (a.urgent != b.urgent) return a.urgent > b.urgent;
            return a.localScore > b.localScore;
        });

        constexpr std::size_t kMaxPreCandidates = 22;
        if (preCandidates.size() > kMaxPreCandidates) {
            std::size_t keep = kMaxPreCandidates;
            while (keep < preCandidates.size() && preCandidates[keep].urgent) {
                ++keep;
            }
            preCandidates.resize(keep);
        }

        // Pass 2: Validate legality & evaluate only the top ~22 pre-candidates.
        struct RankedMove {
            Point pos;
            int score;
            bool tactical;
            bool selfAtari;
        };
        std::vector<RankedMove> legalMoves;
        legalMoves.reserve(preCandidates.size());
        bool scanTimedOut = false;

        for (const PreCandidate& pre : preCandidates) {
            if ((deadline && std::chrono::steady_clock::now() >= *deadline) ||
                isCancelled(cancelRequested)) {
                if (timeOut) {
                    *timeOut = true;
                }
                scanTimedOut = true;
                break;
            }

            SessionSnapshot tempState = state;
            if (!tryPlayStone(tempState, pre.pos)) {
                continue;
            }
            if (containsPosition(positionHistory, tempState.board)) {
                continue;
            }

            const bool capturedStone = (me == Stone::Black)
                ? (tempState.capturedByBlack > state.capturedByBlack)
                : (tempState.capturedByWhite > state.capturedByWhite);

            bool selfAtari = false;
            if (!capturedStone) {
                const std::vector<Point> ownGroup = findGroup(tempState, pre.pos);
                if (countLiberties(tempState, ownGroup) == 1) {
                    selfAtari = true;
                }
            }

            const int eval = evaluatePosition(tempState, aiColor);
            legalMoves.push_back({ pre.pos, eval, capturedStone || pre.urgent, selfAtari });
        }

        // Fallback if all filtered points were illegal (e.g., very late endgame): scan board for any legal non-eye move.
        if (legalMoves.empty() && !scanTimedOut) {
            for (int c = 0; c < n; ++c) {
                for (int r = 0; r < n; ++r) {
                    if (state.board[c][r] != Stone::Empty || isOwnEyePoint(state.board, c, r, me)) {
                        continue;
                    }
                    Point pos{ static_cast<std::size_t>(c), static_cast<std::size_t>(r) };
                    SessionSnapshot tempState = state;
                    if (tryPlayStone(tempState, pos) && !containsPosition(positionHistory, tempState.board)) {
                        legalMoves.push_back({ pos, evaluatePosition(tempState, aiColor), false, false });
                        if (legalMoves.size() >= 12) {
                            break;
                        }
                    }
                }
                if (legalMoves.size() >= 12) {
                    break;
                }
            }
        }

        if (legalMoves.empty()) {
            SessionSnapshot passState = state;
            if (tryPass(passState)) {
                return { { true, { 0, 0 } } };
            }
            throw std::runtime_error("No legal moves available and cannot pass.");
        }

        // Prefer non-self-atari moves; order best-first for strong Alpha-Beta pruning.
        std::vector<RankedMove> ordered;
        ordered.reserve(legalMoves.size());
        for (const RankedMove& m : legalMoves) {
            if (!m.selfAtari) {
                ordered.push_back(m);
            }
        }
        if (ordered.empty()) {
            ordered = legalMoves;
        }

        std::stable_sort(ordered.begin(), ordered.end(), [maximizingPlayer](const RankedMove& a, const RankedMove& b) {
            return maximizingPlayer ? (a.score > b.score) : (a.score < b.score);
        });

        constexpr std::size_t kMaxCandidates = 12;
        std::vector<Move> candidates;
        candidates.reserve(kMaxCandidates + 2);
        for (std::size_t i = 0; i < std::min(ordered.size(), kMaxCandidates); ++i) {
            candidates.push_back({ false, ordered[i].pos });
        }

        // Offer pass if opponent just passed (so AI can accept a winning pass).
        if (!scanTimedOut && state.consecutivePasses > 0) {
            SessionSnapshot passState = state;
            if (tryPass(passState)) {
                candidates.push_back({ true, { 0, 0 } });
            }
        }

        return candidates;
    }

    int minimaxScore(const SessionSnapshot& state, int depth, bool maximizingPlayer, Stone aiColor, const PositionHistory& positionHistory) {
        if (depth <= 0 || state.phase != GamePhase::Playing) {
            return evaluatePosition(state, aiColor);
        }
        std::vector<Move> candidateMoves = generateCandidateMoves(state, aiColor, maximizingPlayer, positionHistory);
        if (candidateMoves.empty()) {
            return evaluatePosition(state, aiColor);
        }
        int bestScore = maximizingPlayer ? std::numeric_limits<int>::lowest() : std::numeric_limits<int>::max();
        bool foundChild = false;
        for (const Move& move : candidateMoves) {
            SessionSnapshot nextState = state;
            PositionHistory branchHistory = positionHistory;
            if (move.isPass) {
                if (tryPass(nextState)) {
                    foundChild = true;
                } else {
                    continue; // Skip this move if passing is not allowed
                }
            } else {
                if (!tryPlayStone(nextState, move.position)) {
                    continue; // Skip this move if it's not legal
                }
                if (containsPosition(positionHistory, nextState.board)) {
                    continue;
                }
                branchHistory.push_back(nextState.board);
                nextState.positionHistorySize = branchHistory.size();
                foundChild = true;
            }
            int score = minimaxScore(nextState, depth - 1, !maximizingPlayer, aiColor, branchHistory);
            if (maximizingPlayer) {
                bestScore = std::max(score, bestScore);
            } else {
                bestScore = std::min(score, bestScore);
            }
        }
        return foundChild ? bestScore : evaluatePosition(state, aiColor);
    }

    int alphaBetaScore(const SessionSnapshot& state, int depth, bool maximizingPlayer, Stone aiColor, int alpha, int beta, std::chrono::steady_clock::time_point deadline, bool& timedOut, const PositionHistory& positionHistory, const std::atomic<bool>* cancelRequested) {
        if (std::chrono::steady_clock::now() >= deadline || isCancelled(cancelRequested)) {
            timedOut = true;
            return evaluatePosition(state, aiColor);
        }
        if (depth <= 0 || state.phase != GamePhase::Playing) {
            return evaluatePosition(state, aiColor);
        }
        std::vector<Move> candidateMoves = generateCandidateMoves(state, aiColor, maximizingPlayer, positionHistory, &deadline, &timedOut, cancelRequested);
        if (timedOut || candidateMoves.empty()) {
            return evaluatePosition(state, aiColor);
        }
        bool foundChild = false;
        int bestScore = maximizingPlayer ? std::numeric_limits<int>::lowest() : std::numeric_limits<int>::max();
        for (const Move& move : candidateMoves) {
            SessionSnapshot nextState = state;
            PositionHistory branchHistory = positionHistory;
            if (move.isPass) {
                if (tryPass(nextState)) {
                    foundChild = true;
                } else {
                    continue; // Skip this move if passing is not allowed
                }
            } else {
                if (!tryPlayStone(nextState, move.position)) {
                    continue; // Skip this move if it's not legal
                }
                if (containsPosition(positionHistory, nextState.board)) {
                    continue;
                }
                branchHistory.push_back(nextState.board);
                nextState.positionHistorySize = branchHistory.size();
                foundChild = true;
            }
            int score = alphaBetaScore(nextState, depth - 1, !maximizingPlayer, aiColor, alpha, beta, deadline, timedOut, branchHistory, cancelRequested);
            if (timedOut) {
                return evaluatePosition(state, aiColor);
            }
            if (maximizingPlayer) {
                bestScore = std::max(score, bestScore);
                alpha = std::max(alpha, score);
                if (beta <= alpha) {
                    break; // Beta cut-off
                }
            } else {
                bestScore = std::min(score, bestScore);
                beta = std::min(beta, score);
                if (beta <= alpha) {
                    break; // Alpha cut-off
                }
            }
        }
        return foundChild ? bestScore : evaluatePosition(state, aiColor);
    }
}

Move chooseMediumMove(const SessionSnapshot& state, Stone aiColor, const PositionHistory& positionHistory) {
    if (state.positionHistorySize == 0 ||
        state.positionHistorySize > positionHistory.size()) {
        throw std::invalid_argument("Invalid position history.");
    }
    PositionHistory truncatedPositionHistory(positionHistory.begin(), positionHistory.begin() + state.positionHistorySize);
    std::vector<Move> candidateMoves = generateCandidateMoves(state, aiColor, true, truncatedPositionHistory);
    bool foundChild = false;
    int bestScore = std::numeric_limits<int>::lowest();
    Move bestMove = {true, {0, 0}}; // Default to pass if no legal moves are found
    for (const Move& move : candidateMoves) {
        SessionSnapshot nextState = state;
        PositionHistory branchHistory = truncatedPositionHistory;
        if (move.isPass) {
            if (!tryPass(nextState)) {
                continue; // Skip this move if passing is not allowed
            }
        } else {
            if (!tryPlayStone(nextState, move.position)) {
                continue; // Skip this move if it's not legal
            }
            branchHistory.push_back(nextState.board);
            nextState.positionHistorySize = branchHistory.size();
        }
        int score = minimaxScore(nextState, 1, false, aiColor, branchHistory);
        if (!foundChild || score > bestScore) {
            bestScore = score;
            bestMove = move;
        }
        foundChild = true;
    }
    if (!foundChild) {
        throw std::runtime_error("No legal moves available for the AI.");
    }
    return bestMove;
}

Move chooseHardMove(const SessionSnapshot& state, Stone aiColor, const PositionHistory& positionHistory, const std::atomic<bool>* cancelRequested) {
    if (state.positionHistorySize == 0 ||
        state.positionHistorySize > positionHistory.size()) {
        throw std::invalid_argument("Invalid position history.");
    }
    PositionHistory truncatedPositionHistory(positionHistory.begin(), positionHistory.begin() + state.positionHistorySize);
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(1000); // 1 second time limit
    bool timedOut = false;
    std::vector<Move> candidateMoves = generateCandidateMoves(state, aiColor, true, truncatedPositionHistory, &deadline, &timedOut, cancelRequested);
    if (candidateMoves.empty()) {
        throw std::runtime_error("No legal moves available for the AI.");
    }
    if (candidateMoves.size() == 1) {
        return candidateMoves[0];
    }

    Move bestMove = candidateMoves[0];
    // AI-assisted (W09): see AI02.
    constexpr int kMaxHardDepth = 4;
    for (int depth = 1;
         depth <= kMaxHardDepth && std::chrono::steady_clock::now() < deadline &&
             !isCancelled(cancelRequested);
         ++depth) {
        timedOut = false;
        bool foundChild = false;
        int bestScore = std::numeric_limits<int>::lowest();
        int alpha = std::numeric_limits<int>::lowest();
        int beta = std::numeric_limits<int>::max();
        Move iterationBestMove = bestMove;

        for (const Move& move : candidateMoves) {
            SessionSnapshot nextState = state;
            PositionHistory branchHistory = truncatedPositionHistory;
            if (move.isPass) {
                if (!tryPass(nextState)) {
                    continue; // Skip this move if passing is not allowed
                }
            } else {
                if (!tryPlayStone(nextState, move.position)) {
                    continue; // Skip this move if it's not legal
                }
                branchHistory.push_back(nextState.board);
                nextState.positionHistorySize = branchHistory.size();
            }
            int score = alphaBetaScore(nextState, depth - 1, false, aiColor, alpha, beta, deadline, timedOut, branchHistory, cancelRequested);
            if (timedOut || std::chrono::steady_clock::now() >= deadline ||
                isCancelled(cancelRequested)) {
                timedOut = true;
                break;
            }
            if (!foundChild || score > bestScore) {
                bestScore = score;
                iterationBestMove = move;
            }
            alpha = std::max(alpha, score);
            foundChild = true;
        }

        if (timedOut || std::chrono::steady_clock::now() >= deadline ||
            isCancelled(cancelRequested)) {
            timedOut = true;
            break;
        }
        if (!foundChild) {
            throw std::runtime_error("No legal moves available for the AI.");
        }
        bestMove = iterationBestMove;
        auto foundMove = std::find_if(candidateMoves.begin(), candidateMoves.end(), [&bestMove](const Move& move) {
            return move.isPass == bestMove.isPass &&
                (bestMove.isPass ||
                    (move.position.col == bestMove.position.col &&
                        move.position.row == bestMove.position.row));
        });
        if (foundMove != candidateMoves.end()) {
            std::iter_swap(candidateMoves.begin(), foundMove);
        }
    }

    return bestMove;
}

// =============================================================================
// BEGIN AI-GENERATED SECTION (W09): see AI01 (Ultimate AI)
// Multi-threaded MCTS + RAVE + heavy playouts + heuristic priors
// =============================================================================
// Uses root-parallel Monte Carlo Tree Search across multiple CPU threads:
//   - FastBoard with precomputed neighbor tables, O(1) empty list, and Zobrist hash
//   - Heavy playout policy (atari capture/save + 3x3 local fights + eye/self-atari rules)
//   - Heuristic move priors and candidate pruning for 9x9, 13x13, and 19x19
//   - RAVE (Rapid Action Value Estimation) for fast convergence
//   - Up to 8 parallel worker threads searching for 1500 ms wall-clock, then
//     combining their root visit/win counts (zero locks during search).
// =============================================================================
namespace ultimate_ai {

constexpr int kMaxSize = 19;
constexpr int kMaxCells = kMaxSize * kMaxSize;
constexpr int kPass = -1;

constexpr double kExploration = 0.7;
constexpr double kRaveBias = 0.0025;
constexpr double kPriorVisits = 6.0;
constexpr int kUltimateTimeMs = 1500;
constexpr unsigned int kMaxThreads = 8;

using Clock = std::chrono::steady_clock;

struct Rng {
    std::uint32_t state;
    explicit Rng(std::uint32_t seed) : state(seed != 0 ? seed : 1u) {}
    std::uint32_t next() {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }
    int below(int n) { return static_cast<int>(next() % static_cast<std::uint32_t>(n)); }
};

Stone opposite(Stone stone) {
    return stone == Stone::Black ? Stone::White : Stone::Black;
}

struct ZobristTable {
    std::uint64_t key[kMaxCells][3];
    ZobristTable() {
        std::uint64_t x = 0x9E3779B97F4A7C15ULL;
        auto next64 = [&x]() {
            x ^= x >> 12;
            x ^= x << 25;
            x ^= x >> 27;
            return x * 0x2545F4914F6CDD1DULL;
        };
        for (int p = 0; p < kMaxCells; ++p) {
            key[p][0] = 0;
            key[p][1] = next64();
            key[p][2] = next64();
        }
    }
};

const ZobristTable& zobrist() {
    static const ZobristTable table;
    return table;
}

int stoneColorIndex(Stone s) {
    return s == Stone::Black ? 1 : (s == Stone::White ? 2 : 0);
}

std::uint64_t hashBoardGrid(const BoardGrid& grid) {
    const auto& z = zobrist();
    const int n = static_cast<int>(grid.size());
    std::uint64_t h = 0;
    for (int col = 0; col < n; ++col) {
        for (int row = 0; row < n; ++row) {
            const int c = stoneColorIndex(grid[col][row]);
            if (c != 0) {
                h ^= z.key[col * n + row][c];
            }
        }
    }
    return h;
}

struct BoardGeometry {
    int n = 0;
    int nbCount[kMaxCells];
    int nb[kMaxCells][4];
    int diagCount[kMaxCells];
    int diag[kMaxCells][4];
    int ring3x3Count[kMaxCells];
    int ring3x3[kMaxCells][8];
    int edgeDist[kMaxCells];

    void init(int size) {
        if (n == size) {
            return;
        }
        n = size;
        const int orthoDc[4] = { -1, 1, 0, 0 };
        const int orthoDr[4] = { 0, 0, -1, 1 };
        const int diagDc[4] = { -1, -1, 1, 1 };
        const int diagDr[4] = { -1, 1, -1, 1 };

        for (int col = 0; col < n; ++col) {
            for (int row = 0; row < n; ++row) {
                const int p = col * n + row;
                edgeDist[p] = std::min({ col, row, n - 1 - col, n - 1 - row });

                int nc = 0;
                for (int k = 0; k < 4; ++k) {
                    const int c = col + orthoDc[k];
                    const int r = row + orthoDr[k];
                    if (c >= 0 && c < n && r >= 0 && r < n) {
                        nb[p][nc++] = c * n + r;
                    }
                }
                nbCount[p] = nc;

                int dc = 0;
                for (int k = 0; k < 4; ++k) {
                    const int c = col + diagDc[k];
                    const int r = row + diagDr[k];
                    if (c >= 0 && c < n && r >= 0 && r < n) {
                        diag[p][dc++] = c * n + r;
                    }
                }
                diagCount[p] = dc;

                int rc = 0;
                for (int k = 0; k < nc; ++k) ring3x3[p][rc++] = nb[p][k];
                for (int k = 0; k < dc; ++k) ring3x3[p][rc++] = diag[p][k];
                ring3x3Count[p] = rc;
            }
        }
    }
};

BoardGeometry g_geo;

// Thread-local scratch memory so worker threads never share mutable state.
thread_local int g_stoneMark[kMaxCells];
thread_local int g_libertyMark[kMaxCells];
thread_local int g_markStamp = 0;
thread_local int g_groupStones[kMaxCells];

thread_local int g_amafMark[kMaxCells];
thread_local Stone g_amafColor[kMaxCells];
thread_local int g_amafStamp = 0;

int newStamp() {
    if (g_markStamp == INT_MAX) {
        for (int i = 0; i < kMaxCells; ++i) {
            g_stoneMark[i] = 0;
            g_libertyMark[i] = 0;
        }
        g_markStamp = 0;
    }
    return ++g_markStamp;
}

int newAmafStamp() {
    if (g_amafStamp == INT_MAX) {
        for (int i = 0; i < kMaxCells; ++i) {
            g_amafMark[i] = 0;
        }
        g_amafStamp = 0;
    }
    return ++g_amafStamp;
}

void recordAmaf(int p, Stone color, int stamp) {
    if (p != kPass && g_amafMark[p] != stamp) {
        g_amafMark[p] = stamp;
        g_amafColor[p] = color;
    }
}

struct GroupInfo {
    int size = 0;
    int liberties = 0;
    int lastLiberty = -1;
};

struct FastBoard {
    int n = 0;
    int numCells = 0;
    Stone cells[kMaxCells];
    int emptyList[kMaxCells];
    int emptyPos[kMaxCells];
    int emptyCount = 0;

    Stone toMove = Stone::Black;
    int koPoint = -1;
    int lastMove = kPass;
    int passes = 0;
    std::uint64_t hash = 0;

    void setStone(int p, Stone color) {
        const Stone old = cells[p];
        if (old == color) {
            return;
        }
        const auto& z = zobrist();
        if (old != Stone::Empty) {
            hash ^= z.key[p][stoneColorIndex(old)];
        }
        if (color != Stone::Empty) {
            hash ^= z.key[p][stoneColorIndex(color)];
        }
        cells[p] = color;

        if (old == Stone::Empty && color != Stone::Empty) {
            const int idx = emptyPos[p];
            const int last = emptyList[--emptyCount];
            emptyList[idx] = last;
            emptyPos[last] = idx;
            emptyPos[p] = -1;
        } else if (old != Stone::Empty && color == Stone::Empty) {
            emptyPos[p] = emptyCount;
            emptyList[emptyCount++] = p;
        }
    }

    GroupInfo scanGroup(int start) const {
        GroupInfo info;
        const Stone color = cells[start];
        const int stamp = newStamp();
        g_groupStones[0] = start;
        g_stoneMark[start] = stamp;
        info.size = 1;
        for (int i = 0; i < info.size; ++i) {
            const int cur = g_groupStones[i];
            const int count = g_geo.nbCount[cur];
            const int* nb = g_geo.nb[cur];
            for (int k = 0; k < count; ++k) {
                const int q = nb[k];
                if (cells[q] == Stone::Empty) {
                    if (g_libertyMark[q] != stamp) {
                        g_libertyMark[q] = stamp;
                        ++info.liberties;
                        info.lastLiberty = q;
                    }
                } else if (cells[q] == color && g_stoneMark[q] != stamp) {
                    g_stoneMark[q] = stamp;
                    g_groupStones[info.size++] = q;
                }
            }
        }
        return info;
    }

    bool isOwnEye(int p, Stone color) const {
        if (cells[p] != Stone::Empty) {
            return false;
        }
        const int nc = g_geo.nbCount[p];
        const int* nb = g_geo.nb[p];
        for (int k = 0; k < nc; ++k) {
            if (cells[nb[k]] != color) {
                return false;
            }
        }
        const Stone enemy = opposite(color);
        const int dc = g_geo.diagCount[p];
        const int* dg = g_geo.diag[p];
        int enemyDiagonals = 0;
        for (int k = 0; k < dc; ++k) {
            if (cells[dg[k]] == enemy) {
                ++enemyDiagonals;
            }
        }
        return dc < 4 ? enemyDiagonals == 0 : enemyDiagonals <= 1;
    }

    bool play(int p, bool rejectSelfAtari = false) {
        if (p == kPass) {
            ++passes;
            koPoint = -1;
            lastMove = kPass;
            toMove = opposite(toMove);
            return true;
        }
        if (cells[p] != Stone::Empty || p == koPoint) {
            return false;
        }

        const Stone me = toMove;
        const Stone enemy = opposite(me);

        const int nc = g_geo.nbCount[p];
        const int* nb = g_geo.nb[p];
        int emptyNeighbors = 0;
        bool touchesEnemy = false;
        for (int k = 0; k < nc; ++k) {
            const Stone s = cells[nb[k]];
            if (s == Stone::Empty) {
                ++emptyNeighbors;
            } else if (s == enemy) {
                touchesEnemy = true;
            }
        }

        setStone(p, me);

        if (!touchesEnemy && emptyNeighbors >= 2) {
            koPoint = -1;
            lastMove = p;
            passes = 0;
            toMove = enemy;
            return true;
        }

        int captured = 0;
        int capturedPoint = -1;
        if (touchesEnemy) {
            for (int k = 0; k < nc; ++k) {
                const int q = nb[k];
                if (cells[q] != enemy) {
                    continue;
                }
                const GroupInfo enemyGroup = scanGroup(q);
                if (enemyGroup.liberties == 0) {
                    for (int i = 0; i < enemyGroup.size; ++i) {
                        setStone(g_groupStones[i], Stone::Empty);
                    }
                    captured += enemyGroup.size;
                    capturedPoint = q;
                }
            }
        }

        if (emptyNeighbors < 2 || captured == 1) {
            const GroupInfo own = scanGroup(p);
            const bool suicide = own.liberties == 0;
            const bool selfAtari = rejectSelfAtari && captured == 0 &&
                                   own.liberties == 1 && own.size >= 2;
            if (suicide || selfAtari) {
                setStone(p, Stone::Empty);
                return false;
            }
            koPoint = (captured == 1 && own.size == 1 && own.liberties == 1) ? capturedPoint : -1;
        } else {
            koPoint = -1;
        }

        lastMove = p;
        passes = 0;
        toMove = enemy;
        return true;
    }

    double scoreForBlack(double komi) const {
        double score = -komi;
        for (int p = 0; p < numCells; ++p) {
            Stone owner = cells[p];
            if (owner == Stone::Empty) {
                const int nc = g_geo.nbCount[p];
                const int* nb = g_geo.nb[p];
                owner = cells[nb[0]];
                for (int k = 1; k < nc; ++k) {
                    if (cells[nb[k]] != owner) {
                        owner = Stone::Empty;
                        break;
                    }
                }
            }
            if (owner == Stone::Black) {
                score += 1.0;
            } else if (owner == Stone::White) {
                score -= 1.0;
            }
        }
        return score;
    }
};

int trySaveGroupInAtari(FastBoard& board, int groupStone) {
    const Stone me = board.toMove;
    const Stone enemy = opposite(me);
    const GroupInfo ours = board.scanGroup(groupStone);
    if (ours.liberties != 1) {
        return kPass;
    }
    const int escapeLiberty = ours.lastLiberty;

    int savedCount = ours.size;
    int myStones[kMaxCells];
    for (int i = 0; i < savedCount; ++i) {
        myStones[i] = g_groupStones[i];
    }

    for (int i = 0; i < savedCount; ++i) {
        const int s = myStones[i];
        const int nc = g_geo.nbCount[s];
        const int* nb = g_geo.nb[s];
        for (int k = 0; k < nc; ++k) {
            const int q = nb[k];
            if (board.cells[q] == enemy) {
                const GroupInfo eg = board.scanGroup(q);
                if (eg.liberties == 1 && board.play(eg.lastLiberty)) {
                    return eg.lastLiberty;
                }
            }
        }
    }

    if (board.play(escapeLiberty, true)) {
        return escapeLiberty;
    }
    return kPass;
}

int playPolicyMove(FastBoard& board, Rng& rng) {
    const Stone me = board.toMove;
    const int last = board.lastMove;

    if (last != kPass && board.cells[last] != Stone::Empty) {
        const GroupInfo lastGroup = board.scanGroup(last);
        if (lastGroup.liberties == 1 && board.play(lastGroup.lastLiberty)) {
            return lastGroup.lastLiberty;
        }

        const int nc = g_geo.nbCount[last];
        const int* nb = g_geo.nb[last];
        for (int k = 0; k < nc; ++k) {
            if (board.cells[nb[k]] == me) {
                const int move = trySaveGroupInAtari(board, nb[k]);
                if (move != kPass) {
                    return move;
                }
            }
        }

        if (rng.below(10) < 7) {
            const int rc = g_geo.ring3x3Count[last];
            const int* ring = g_geo.ring3x3[last];
            int localEmpty[8];
            int localCount = 0;
            for (int k = 0; k < rc; ++k) {
                const int p = ring[k];
                if (board.cells[p] == Stone::Empty && !board.isOwnEye(p, me)) {
                    localEmpty[localCount++] = p;
                }
            }
            while (localCount > 0) {
                const int i = rng.below(localCount);
                const int p = localEmpty[i];
                if (board.play(p, true)) {
                    return p;
                }
                localEmpty[i] = localEmpty[--localCount];
            }
        }
    }

    const int totalEmpty = board.emptyCount;
    if (totalEmpty > 0) {
        const int probes = std::min(totalEmpty, 16);
        for (int t = 0; t < probes; ++t) {
            const int p = board.emptyList[rng.below(totalEmpty)];
            if (!board.isOwnEye(p, me) && board.play(p, true)) {
                return p;
            }
        }
        const int start = rng.below(totalEmpty);
        for (int offset = 0; offset < totalEmpty; ++offset) {
            const int p = board.emptyList[(start + offset) % totalEmpty];
            if (!board.isOwnEye(p, me) && board.play(p, true)) {
                return p;
            }
        }
    }

    board.play(kPass);
    return kPass;
}

Stone runPlayout(FastBoard board, Rng& rng, int amafStamp) {
    const int maxMoves = 2 * board.numCells + 40;
    for (int moves = 0; board.passes < 2 && moves < maxMoves; ++moves) {
        const Stone mover = board.toMove;
        const int move = playPolicyMove(board, rng);
        recordAmaf(move, mover, amafStamp);
    }
    return board.scoreForBlack(kKomi) > 0.0 ? Stone::Black : Stone::White;
}

struct ScoredMove {
    int move;
    int score;
    bool urgent;
};

bool isStarPoint(int col, int row, int n) {
    if (n == 19) {
        return (col == 3 || col == 9 || col == 15) && (row == 3 || row == 9 || row == 15);
    }
    if (n == 13) {
        return (col == 3 || col == 6 || col == 9) && (row == 3 || row == 6 || row == 9);
    }
    if (n == 9) {
        return (col == 2 || col == 4 || col == 6) && (row == 2 || row == 4 || row == 6);
    }
    return false;
}

ScoredMove evaluateCandidate(const FastBoard& board, int p) {
    const int n = board.n;
    const Stone me = board.toMove;
    const Stone enemy = opposite(me);
    const int col = p / n;
    const int row = p % n;

    int score = 0;
    bool urgent = false;

    const int nc = g_geo.nbCount[p];
    const int* nb = g_geo.nb[p];
    int adjFriendly = 0;
    int adjEnemy = 0;
    int adjEmpty = 0;
    int capturedStones = 0;
    int enemyPutInAtari = 0;
    int savedStones = 0;

    for (int k = 0; k < nc; ++k) {
        const int q = nb[k];
        const Stone s = board.cells[q];
        if (s == Stone::Empty) {
            ++adjEmpty;
        } else if (s == enemy) {
            ++adjEnemy;
            const GroupInfo eg = board.scanGroup(q);
            if (eg.liberties == 1) {
                capturedStones += eg.size;
            } else if (eg.liberties == 2) {
                enemyPutInAtari += eg.size;
            }
        } else if (s == me) {
            ++adjFriendly;
            const GroupInfo fg = board.scanGroup(q);
            if (fg.liberties == 1) {
                savedStones += fg.size;
            }
        }
    }

    if (capturedStones > 0) {
        score += 120 + 25 * capturedStones;
        urgent = true;
    }
    if (savedStones > 0) {
        FastBoard probe = board;
        if (probe.play(p) && probe.scanGroup(p).liberties >= 2) {
            score += 100 + 20 * savedStones;
            urgent = true;
        } else if (capturedStones == 0) {
            score -= 60;
        }
    }
    if (enemyPutInAtari > 0) {
        score += 45 + 10 * enemyPutInAtari;
        urgent = true;
    }

    if (capturedStones == 0 && adjEmpty < 2) {
        FastBoard probe = board;
        if (probe.play(p)) {
            const GroupInfo own = probe.scanGroup(p);
            if (own.liberties == 1) {
                score -= (own.size >= 2 ? 110 : 50);
            }
        }
    }

    if (board.lastMove != kPass) {
        const int lc = board.lastMove / n;
        const int lr = board.lastMove % n;
        const int dist = std::max(std::abs(col - lc), std::abs(row - lr));
        if (dist == 1) {
            score += 34;
        } else if (dist == 2) {
            score += 18;
        } else if (dist == 3) {
            score += 6;
        }
    }

    int diagFriendly = 0;
    int diagEnemy = 0;
    const int dc = g_geo.diagCount[p];
    const int* dg = g_geo.diag[p];
    for (int k = 0; k < dc; ++k) {
        if (board.cells[dg[k]] == me) ++diagFriendly;
        else if (board.cells[dg[k]] == enemy) ++diagEnemy;
    }
    if (adjEnemy > 0) score += 14;
    if (adjFriendly > 0) score += 10;
    if (diagEnemy > 0) score += 12;
    if (diagFriendly > 0) score += 10;

    if (adjFriendly >= 2 && diagFriendly >= 1 && adjEnemy == 0 && capturedStones == 0) {
        score -= 18;
    }

    const int ed = g_geo.edgeDist[p];
    const int stonesOnBoard = board.numCells - board.emptyCount;
    const bool earlyGame = stonesOnBoard < board.numCells / 3;

    if (ed == 0 && !urgent) {
        score -= earlyGame ? 35 : 14;
    } else if (ed == 1 && !urgent && earlyGame && n >= 13) {
        score -= 10;
    } else if ((n >= 13 && (ed == 2 || ed == 3)) || (n == 9 && ed == 2)) {
        score += earlyGame ? 16 : 6;
    }
    if (isStarPoint(col, row, n) && earlyGame) {
        score += 18;
    }

    return { p, score, urgent };
}

int maxCandidatesForSize(int n) {
    if (n <= 9) return 50;
    if (n <= 13) return 45;
    return 40;
}

double scoreToPriorWinRate(int score) {
    const double scaled = 0.50 + 0.28 * std::tanh(static_cast<double>(score) / 80.0);
    return std::max(0.25, std::min(0.80, scaled));
}

std::vector<ScoredMove> generateNodeCandidates(const FastBoard& board) {
    std::vector<ScoredMove> all;
    all.reserve(board.emptyCount);
    const Stone me = board.toMove;

    for (int i = 0; i < board.emptyCount; ++i) {
        const int p = board.emptyList[i];
        if (p == board.koPoint || board.isOwnEye(p, me)) {
            continue;
        }
        all.push_back(evaluateCandidate(board, p));
    }

    const int limit = maxCandidatesForSize(board.n);
    if (static_cast<int>(all.size()) > limit) {
        std::sort(all.begin(), all.end(), [](const ScoredMove& a, const ScoredMove& b) {
            if (a.urgent != b.urgent) return a.urgent > b.urgent;
            return a.score > b.score;
        });
        int keep = limit;
        while (keep < static_cast<int>(all.size()) && all[keep].urgent) {
            ++keep;
        }
        all.resize(keep);
    } else {
        std::sort(all.begin(), all.end(), [](const ScoredMove& a, const ScoredMove& b) {
            return a.score > b.score;
        });
    }
    return all;
}

FastBoard toFastBoard(const SessionSnapshot& state) {
    FastBoard board;
    board.n = static_cast<int>(state.board.size());
    if (board.n < 2 || board.n > kMaxSize) {
        throw std::invalid_argument("Unsupported board size for the AI.");
    }
    g_geo.init(board.n);
    board.numCells = board.n * board.n;
    board.hash = 0;

    for (int p = 0; p < board.numCells; ++p) {
        board.cells[p] = Stone::Empty;
        board.emptyList[p] = p;
        board.emptyPos[p] = p;
    }
    board.emptyCount = board.numCells;

    for (int col = 0; col < board.n; ++col) {
        if (static_cast<int>(state.board[col].size()) != board.n) {
            throw std::invalid_argument("The AI needs a square board.");
        }
        for (int row = 0; row < board.n; ++row) {
            const Stone s = state.board[col][row];
            if (s != Stone::Empty) {
                board.setStone(col * board.n + row, s);
            }
        }
    }

    board.toMove = state.sideToMove;
    board.passes = state.consecutivePasses;
    board.koPoint = -1;
    board.lastMove = kPass;
    if (!state.lastMove.isPass) {
        const int col = static_cast<int>(state.lastMove.position.col);
        const int row = static_cast<int>(state.lastMove.position.row);
        if (col < board.n && row < board.n && board.cells[col * board.n + row] != Stone::Empty) {
            board.lastMove = col * board.n + row;
        }
    }
    return board;
}

bool isLegalInRealEngine(const SessionSnapshot& state, const PositionHistory& history, int p, int n) {
    SessionSnapshot next = state;
    const Point pt{ static_cast<std::size_t>(p / n), static_cast<std::size_t>(p % n) };
    if (!tryPlayStone(next, pt)) {
        return false;
    }
    for (std::size_t i = 0; i < state.positionHistorySize; ++i) {
        if (next.board == history[i]) {
            return false;
        }
    }
    return true;
}

std::vector<ScoredMove> legalRootCandidates(const SessionSnapshot& state, const PositionHistory& history,
                                            const FastBoard& root) {
    std::unordered_set<std::uint64_t> historyHashes;
    historyHashes.reserve(state.positionHistorySize * 2 + 1);
    for (std::size_t i = 0; i < state.positionHistorySize; ++i) {
        historyHashes.insert(hashBoardGrid(history[i]));
    }

    std::vector<ScoredMove> legal;
    legal.reserve(root.emptyCount);
    const Stone me = root.toMove;

    for (int i = 0; i < root.emptyCount; ++i) {
        const int p = root.emptyList[i];
        if (root.isOwnEye(p, me)) {
            continue;
        }
        FastBoard next = root;
        if (!next.play(p)) {
            continue;
        }
        if (historyHashes.count(next.hash) != 0) {
            if (!isLegalInRealEngine(state, history, p, root.n)) {
                continue;
            }
        }
        legal.push_back(evaluateCandidate(root, p));
    }

    const int limit = maxCandidatesForSize(root.n);
    if (static_cast<int>(legal.size()) > limit) {
        std::sort(legal.begin(), legal.end(), [](const ScoredMove& a, const ScoredMove& b) {
            if (a.urgent != b.urgent) return a.urgent > b.urgent;
            return a.score > b.score;
        });
        int keep = limit;
        while (keep < static_cast<int>(legal.size()) && legal[keep].urgent) {
            ++keep;
        }
        legal.resize(keep);
    } else {
        std::sort(legal.begin(), legal.end(), [](const ScoredMove& a, const ScoredMove& b) {
            return a.score > b.score;
        });
    }
    return legal;
}

bool passingWins(const SessionSnapshot& state, Stone aiColor) {
    if (state.consecutivePasses < 1) {
        return false;
    }
    SessionSnapshot afterPass = state;
    if (!tryPass(afterPass) || afterPass.phase != GamePhase::Scoring) {
        return false;
    }
    return evaluatePosition(afterPass, aiColor) > 0;
}

struct Node {
    int move = kPass;
    int parent = -1;
    Stone playerWhoMoved = Stone::Empty;
    std::vector<int> children;
    std::vector<ScoredMove> untriedMoves;

    int visits = 0;
    double wins = 0.0;
    int amafVisits = 0;
    double amafWins = 0.0;
    double priorVisits = 0.0;
    double priorWins = 0.0;
};

int bestRaveChild(const std::vector<Node>& tree, int nodeIndex) {
    const Node& node = tree[nodeIndex];
    const double logParentVisits = std::log(static_cast<double>(node.visits + 1));
    int best = node.children[0];
    double bestScore = -1e9;

    for (int childIndex : node.children) {
        const Node& child = tree[childIndex];
        const double totalN = static_cast<double>(child.visits) + child.priorVisits;
        const double q = (child.wins + child.priorWins) / totalN;
        const double u = kExploration * std::sqrt(logParentVisits / (static_cast<double>(child.visits) + 1.0));

        double value = q;
        if (child.amafVisits > 0) {
            const double n = static_cast<double>(child.visits);
            const double amafN = static_cast<double>(child.amafVisits);
            const double beta = amafN / (n + amafN + kRaveBias * n * amafN);
            const double rave = child.amafWins / amafN;
            value = (1.0 - beta) * q + beta * rave;
        }

        const double score = value + u;
        if (score > bestScore) {
            bestScore = score;
            best = childIndex;
        }
    }
    return best;
}

struct RootMoveStats {
    int move = kPass;
    int visits = 0;
    double wins = 0.0;
};

// Runs one independent MCTS + RAVE tree on a worker thread and returns its
// root child visit/win counts.
std::vector<RootMoveStats> runMctsWorker(const FastBoard& root, const std::vector<ScoredMove>& rootMoves,
                                         Clock::time_point deadline, std::uint32_t seed,
                                         const std::atomic<bool>* cancelRequested) {
    Rng rng(seed);
    std::vector<ScoredMove> reversedMoves(rootMoves.rbegin(), rootMoves.rend());

    std::vector<Node> tree;
    tree.reserve(8192);
    Node rootNode;
    rootNode.playerWhoMoved = opposite(root.toMove);
    rootNode.untriedMoves = std::move(reversedMoves);
    tree.push_back(std::move(rootNode));

    while (Clock::now() < deadline && !isCancelled(cancelRequested)) {
        FastBoard board = root;
        int node = 0;
        const int amafStamp = newAmafStamp();

        // 1. Selection
        while (tree[node].untriedMoves.empty() && !tree[node].children.empty()) {
            node = bestRaveChild(tree, node);
            const Stone mover = board.toMove;
            board.play(tree[node].move);
            recordAmaf(tree[node].move, mover, amafStamp);
        }

        // 2. Expansion
        while (!tree[node].untriedMoves.empty()) {
            const ScoredMove cand = tree[node].untriedMoves.back();
            tree[node].untriedMoves.pop_back();
            const Stone mover = board.toMove;
            if (!board.play(cand.move)) {
                continue;
            }
            recordAmaf(cand.move, mover, amafStamp);

            Node child;
            child.move = cand.move;
            child.parent = node;
            child.playerWhoMoved = mover;
            child.priorVisits = kPriorVisits;
            child.priorWins = kPriorVisits * scoreToPriorWinRate(cand.score);

            tree.push_back(std::move(child));
            const int childIndex = static_cast<int>(tree.size()) - 1;
            tree[node].children.push_back(childIndex);
            node = childIndex;
            break;
        }

        // Lazily generate grandchildren when revisiting a previously expanded leaf.
        if (tree[node].visits > 0 && tree[node].children.empty() && tree[node].untriedMoves.empty() && board.passes < 2) {
            std::vector<ScoredMove> cands = generateNodeCandidates(board);
            std::reverse(cands.begin(), cands.end());
            tree[node].untriedMoves = std::move(cands);
        }

        // 3. Simulation
        const Stone winner = runPlayout(board, rng, amafStamp);

        // 4. Backpropagation (real stats + RAVE stats)
        for (int i = node; i != -1; i = tree[i].parent) {
            ++tree[i].visits;
            if (winner == tree[i].playerWhoMoved) {
                tree[i].wins += 1.0;
            }
            for (int childIndex : tree[i].children) {
                Node& child = tree[childIndex];
                if (child.move != kPass &&
                    g_amafMark[child.move] == amafStamp &&
                    g_amafColor[child.move] == child.playerWhoMoved) {
                    ++child.amafVisits;
                    if (winner == child.playerWhoMoved) {
                        child.amafWins += 1.0;
                    }
                }
            }
        }
    }

    std::vector<RootMoveStats> stats;
    stats.reserve(tree[0].children.size());
    for (int childIndex : tree[0].children) {
        stats.push_back({ tree[childIndex].move, tree[childIndex].visits, tree[childIndex].wins });
    }
    return stats;
}

} // namespace ultimate_ai

Move chooseUltimateMove(const SessionSnapshot& state, Stone aiColor, const PositionHistory& positionHistory, const std::atomic<bool>* cancelRequested) {
    using namespace ultimate_ai;

    if (state.positionHistorySize == 0 || state.positionHistorySize > positionHistory.size()) {
        throw std::invalid_argument("Invalid position history.");
    }
    if (state.phase != GamePhase::Playing) {
        throw std::invalid_argument("Cannot choose a move when the game is not in the Playing phase.");
    }
    if (aiColor != state.sideToMove) {
        throw std::invalid_argument("It is not the AI's turn.");
    }

    const Move pass{ true, {0, 0} };
    if (passingWins(state, aiColor)) {
        return pass;
    }

    const Clock::time_point deadline = Clock::now() + std::chrono::milliseconds(kUltimateTimeMs);
    const FastBoard root = toFastBoard(state);
    (void)zobrist(); // Ensure static Zobrist table is initialized before launching threads.

    std::vector<ScoredMove> rootMoves = legalRootCandidates(state, positionHistory, root);
    if (rootMoves.empty()) {
        return pass;
    }

    unsigned int threadCount = std::thread::hardware_concurrency();
    if (threadCount == 0) {
        threadCount = 4;
    }
    threadCount = std::min(threadCount, kMaxThreads);

    const std::uint32_t baseSeed = static_cast<std::uint32_t>(Clock::now().time_since_epoch().count());
    std::vector<std::vector<RootMoveStats>> allResults(threadCount);
    std::vector<std::thread> workers;
    workers.reserve(threadCount > 1 ? threadCount - 1 : 0);

    for (unsigned int t = 1; t < threadCount; ++t) {
        const std::uint32_t seed = baseSeed ^ (t * 0x9E3779B9u + 0x12345u);
        workers.emplace_back([&, t, seed, cancelRequested]() {
            allResults[t] = runMctsWorker(root, rootMoves, deadline, seed, cancelRequested);
        });
    }
    allResults[0] = runMctsWorker(root, rootMoves, deadline, baseSeed ^ 0x54321u, cancelRequested);

    for (std::thread& worker : workers) {
        worker.join();
    }

    // Combine visit and win counts from all threads for every root candidate.
    int totalVisits[kMaxCells] = {};
    double totalWins[kMaxCells] = {};
    for (const auto& threadStats : allResults) {
        for (const RootMoveStats& s : threadStats) {
            if (s.move >= 0 && s.move < root.numCells) {
                totalVisits[s.move] += s.visits;
                totalWins[s.move] += s.wins;
            }
        }
    }

    int bestMove = rootMoves[0].move;
    int bestVisits = -1;
    double bestRate = -1.0;
    for (const ScoredMove& cand : rootMoves) {
        const int v = totalVisits[cand.move];
        const double r = v > 0 ? totalWins[cand.move] / v : 0.0;
        if (v > bestVisits || (v == bestVisits && r > bestRate)) {
            bestVisits = v;
            bestRate = r;
            bestMove = cand.move;
        }
    }

    if (state.consecutivePasses >= 1 && bestVisits > 0 && bestRate < 0.05) {
        return pass;
    }
    if (!isLegalInRealEngine(state, positionHistory, bestMove, root.n)) {
        return pass;
    }
    return Move{ false, { static_cast<std::size_t>(bestMove / root.n), static_cast<std::size_t>(bestMove % root.n) } };
}
// =============================================================================
// END AI-GENERATED SECTION (W09): see AI01 (Ultimate AI)
// =============================================================================