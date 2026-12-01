# Go Game

A desktop Go game project written in C++17 with a Raylib interface and a separate game-rules engine. It is being developed as a first-term final project for CS160 – Introduction to Computer Science (FIT – VNU-HCMUS).

## Team

- Tran Hung Tien (`26125081`)
- Tran Viet Hung (`26125026`)

## Current status

The project currently includes:

- A Raylib GUI with main menu, board-size selection (9×9, 13×13, 19×19), game-mode selection (Player vs Player and Player vs AI), AI difficulty selection, and board/stone skin customization.
- Full interactive gameplay wired to the engine: stone placement, hover previews, last-move and capture markers, pointless-move warnings, passing, resigning, Undo/Redo, and Save/Continue.
- A game engine (`game_engine.cpp`) enforcing Go rules: captures, liberty counting, suicide prevention, positional superko, passing, automatic dead-stone proposals with bounded capture search, interactive dead-group toggling during scoring, territory proposals, and score acceptance.
- Chinese area scoring with **7.5 komi** for White.
- JSON save/load (`save_load.cpp`) using `nlohmann/json`, preserving the full Undo, Redo, and position histories across `playing`, `scoring`, and `finished` phases.
- Four AI difficulty levels (`ai.cpp`):
  - **Easy:** chooses a random legal move (avoiding pointless moves when possible).
  - **Medium:** depth-2 minimax search over up to 12 candidate moves per ply (plus tactical capture/saving moves).
  - **Hard:** iterative-deepening alpha-beta search with a soft 1-second time budget.
  - **Ultimate:** multi-threaded Monte Carlo Tree Search (MCTS) with RAVE, heavy local playouts, heuristic priors, and Zobrist superko hashing (up to 8 threads, 1.5-second budget).

## Remaining work

- UI polish & audio: Reset button during gameplay, sound effects / background music with volume controls, Ko/capture notifications, and file-dialog support for Load Game.
- Final automated test suite (`tests/`) and submission deliverables (`docs/Report.pdf`, `docs/WorkDivision.pdf`, updated `docs/AI_Declaration.pdf`, and demo/presentation videos).

## Requirements

- C++17 compiler
- CMake 3.14 or newer
- Git and an internet connection for the first CMake configure, which fetches Raylib 5.5 and `nlohmann/json` 3.12.0

## Build

From the repository root, configure and build with:

```sh
cmake -S . -B build
cmake --build build --config Debug
```

CMake copies the `assets` directory beside the built executable. With the Visual Studio generator on Windows, run:

```powershell
.\build\Debug\GoGame.exe
```

With a single-configuration generator such as Ninja or Make, the executable is typically at `build/GoGame` (or `build/GoGame.exe` on Windows).

## Source layout

- `include/`, `src/` – application, UI, board renderer, game engine, AI, and JSON save/load code.
- `assets/` – board textures, stone sprites, buttons, and fonts.
- `docs/` – project decisions (`DECISIONS.md`) and AI usage declaration (`AI_Declaration.pdf`).

## Project decisions

Black moves first. The internal coordinate convention is zero-based `(col, row)`, matching `board[col][row]`. Supported board sizes are 9×9, 13×13, and 19×19. Rules and design choices are recorded in [`docs/DECISIONS.md`](docs/DECISIONS.md).
