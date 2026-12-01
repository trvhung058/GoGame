# Project Decisions

This document records the architectural and gameplay decisions agreed upon by the team for the C++ Go Game project.

## 1. Technology Stack
* **Language & Standard:** C++17.
* **Build System:** CMake.
* **GUI Library:** Raylib (chosen for the frontend rendering and event loop).
* **Data Serialization:** `nlohmann/json` (header-only, for Save/Load functionality).

## 2. Board and Coordinates
* **Supported Board Sizes:** 9x9, 13x13, and 19x19 boards are supported across the engine, UI, save/load, and AI.
* **Coordinate Convention:** Zero-based `(col, row)` indexing internally in the Game Engine (from `0` to `size - 1`), matching the current `Point` fields and `board[col][row]` representation. The Raylib UI will translate these abstract coordinates into screen pixels.

## 3. Game Rules and Mechanics
* **Starting Player:** Black always plays first.
* **Scoring System:** Chinese scoring (area scoring): count each living stone on the board and each empty intersection that is territory for that color. Captured stones are not added to the score. An empty region is not territory merely because it touches stones of only one color; it must be enclosed by living stones of that color. Board edges can form part of an enclosure but do not claim empty points by themselves. Regions that are open or bordered by both colors are neutral.
* **Komi:** 7.5 points for White to compensate for Black's first-move advantage.
* **Ko Rule:** Positional superko is enforced: a stone move is illegal if, after captures, it recreates any board position that has already occurred in the current game. The initial board counts as an occurred position. Passes are always legal and do not count as plays for the repetition check.
* **Suicide Policy:** Suicide moves (placing a stone that immediately has 0 liberties without capturing enemy stones) are strictly prohibited.

## 4. End-Game and Phase Management
* **Triggering the End-Game:** Two consecutive passes by the players will transition the game from the `"playing"` phase to the `"scoring"` phase.
* **Dead-Stone Selection:** Entering the `"scoring"` phase generates an initial dead-stone proposal (`generateDeadStoneProposal`) using secure-eye checks, enclosure filtering, and a bounded attacker/defender capture search. Players can interactively toggle any stone group's dead/alive status (`toggleDeadGroups`) before accepting or resuming play. Marked stones are excluded from living stones when calculating area score and restored if scoring is canceled. The scoring implementation must not treat every empty region touching only one color as territory; unowned open regions remain neutral.
* **Undo Behavior (PvE):** In Player vs. AI mode, triggering "Undo" will reverse one human/AI *pair* of moves, returning the board directly to the human's turn. 

## 5. Persistence (Save/Load)
* **History Retention:** Loaded games will preserve the full Undo and Redo stacks.
* **Savable Phases:** The game can be saved during the `"playing"`, `"scoring"`, and `"finished"` phases.
* **Errors:** Failed save/load attempts (e.g., corrupted JSON, missing file) will display an error in the GUI and keep the current session intact without crashing.

## 6. AI Parameters
* **Response Budgets (Approximate Targets):**
  * **Easy (Random):** 100 ms
  * **Medium (Minimax):** 300 ms
  * **Hard (Alpha-Beta):** 1,000 ms
  * **Ultimate (Multi-threaded MCTS + RAVE):** 1,500 ms (up to 8 worker threads)
  * Easy and Medium do not currently enforce their response-time targets. Hard uses a soft one-second deadline checked during candidate generation and recursive search. Ultimate uses root-parallel MCTS with RAVE, heavy local 3x3 playouts, heuristic move priors, and Zobrist superko hashing within a 1.5-second wall-clock budget.
* **Medium Search Bound:** Search to depth 2 (the AI move and the opponent's reply), considering at most 12 legal candidate moves at each ply. Rank legal moves by their immediate evaluation from the AI's perspective; keep the 12 highest-scoring moves on the AI's turn and the 12 lowest-scoring moves on the opponent's turn. Shuffle equal-scoring moves before sorting to vary tie choices. This bounds the search to at most 144 move sequences.
* **Hard Search Bound:** Search 3 plies total (the AI's move, the opponent's reply, and the AI's next move), considering at most 12 candidates per ply. Use alpha-beta pruning to skip branches that cannot change the best choice. The search explores at most 1,728 leaf sequences before pruning.
* **Cancellation:** A new action (like hitting Undo or resetting the board) while the AI is calculating will discard the stale AI output safely.
