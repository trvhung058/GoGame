#pragma once

#include "types.h"
#include <atomic>

Move chooseEasyMove(const SessionSnapshot& state, const PositionHistory& positionHistory);
int evaluatePosition(const SessionSnapshot& state, Stone aiColor);
Move chooseMediumMove(const SessionSnapshot& state, Stone aiColor, const PositionHistory& positionHistory);
Move chooseHardMove(const SessionSnapshot& state, Stone aiColor, const PositionHistory& positionHistory, const std::atomic<bool>* cancelRequested = nullptr);
// AI-generated (W09): see AI01 (Ultimate AI difficulty)
Move chooseUltimateMove(const SessionSnapshot& state, Stone aiColor, const PositionHistory& positionHistory, const std::atomic<bool>* cancelRequested = nullptr);