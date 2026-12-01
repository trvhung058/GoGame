#pragma once

#include <vector>
#include <cstddef>
#include "types.h"

inline constexpr double kKomi = 7.5; // Standard komi value for Go

bool isOnBoard(std::size_t col, std::size_t row, std::size_t size);
std::vector<Point> findGroup(const SessionSnapshot& state, Point start);
int countLiberties(const SessionSnapshot& state, const std::vector<Point>& group);
std::vector<Point> findCapturedGroup(const SessionSnapshot& state, Point adjacentEnemyStone);
bool tryPlayStone(SessionSnapshot& state, Point position);
void createInitialState(SessionSnapshot& state, int boardSize);
void resetSession(GameSession& session, int boardSize);
bool tryPass(SessionSnapshot& state);
Score calculateAreaScore(const SessionSnapshot& state, double komi);
TerritoryMap generateTerritoryProposal(const SessionSnapshot& state);
bool reviewScore(SessionSnapshot& state, Stone player, bool accepts);
bool isLegalMove(const GameSession &session, Point position);
bool tryPlayMove(GameSession& session, const Move& move);
bool undoMoves(GameSession& session, std::size_t count);
bool redoMoves(GameSession& session, std::size_t count);
bool toggleDeadGroups(SessionSnapshot& state, Point position);
void initializePositionHistory(GameSession& session);
TerritoryMap estimateTerritoryForWarning(const SessionSnapshot& state);
bool shouldWarnAboutPointlessMove(const GameSession& session, Point position);
DeadStoneMap generateDeadStoneProposal(const SessionSnapshot& state);
std::vector<Point> findLiberties(const SessionSnapshot& state, const std::vector<Point>& group);