# Minesweeper (Démineur) - SDL2

An implementation of the classic **Minesweeper** game written in modern **C** (C23) using the **SDL2** library. Developed as part of the **Informatique de base** curriculum (HEIA-FR / HES-SO).

Built on top of a cross-platform C development framework supporting **Windows** (MSYS2 UCRT64 / MinGW-w64), **Linux**, and **macOS** with **GNU Make**, **GCC** / **Clang**, **clangd**, and **VS Code**. However this particular project is limited to Windows support.

---

## Table of Contents

1. [Project Overview & Status](#project-overview--status)
2. [Implemented Features](#implemented-features)
3. [Controls & Key Bindings](#controls--key-bindings)
4. [Project Structure](#project-structure)
5. [Prerequisites & Toolchain](#prerequisites--toolchain)
6. [Building & Running](#building--running)
7. [Unit Testing](#unit-testing)
8. [Assets & Dependencies](#assets--dependencies)
9. [Code Quality & Tooling](#code-quality--tooling)
10. [Make Targets Reference](#make-targets-reference)
11. [License](#license)

---

## Project Overview & Status

The objective of this project is to build a complete graphical Minesweeper game using SDL2 in C. Development progressed across six practical lab steps (TP01) followed by gameplay polish, dynamic board scaling, code optimization, and unit testing:

- **TP01 - Step 1**: Initial window creation, event loop setup, and BMP texture loading.
- **TP01 - Step 2**: Unified texture array, 2D grid matrix, mouse-to-grid coordinate mapping, and full board rendering.
- **TP01 - Step 3**: Modularized architecture (`definition.h`, `demineur.h`, `demineur.c`), game state machine (`STATE_IDLE`, `STATE_RUN`, `STATE_LOST`, `STATE_WIN`), grid initialization with `creationGrid()`, and bomb reveal with `showBomb()`.
- **TP01 - Step 4**: Upgraded `checkCaseAround()` with 8-neighbor mine counting and boundary checks (*effets de bords*).
- **TP01 - Step 5**: Texture enum refactoring (`listoftexture_t`), structured cell representation (`case_t`), and right-click flag toggling (`toggleFlag()`).
- **TP01 - Step 6**: Recursive flood-fill expansion for empty areas (`checkCaseAround()`) and automatic victory detection (`checkWin()`).
- **Post-TP Enhancements (Current Status)**:
  - Dynamic progressive `NB_BOMBS` scaling formula with compile-time clamping (`20x50` default board = 1,000 cells / 115 mines).
  - Live elapsed game timer in the SDL window title and victory completion report.
  - Celebratory victory animation (`winAnimation()`) with sequential auto-flagging, automatic reveal of remaining safe cells, diagonal golden light wave, and emerald flag pulse.
  - Optimized single-present flood-fill rendering (`revealCellRecursive()`), decoupled headless-safe core logic, removal of legacy TP01 Step 1–2 debug scaffolding, and a complete unit test suite (`tests/test_demineur.c`).

---

## Implemented Features

- **Dynamic Board & Progressive Bomb Scaling (`definition.h`)**:
  - Configurable board dimensions (`MAX_LINE = 20`, `MAX_COLUMN = 50`, tile size `35x35` px, resulting in a `1750 x 700` window).
  - Progressive mine count macro:
    $$\text{RAW\_NB\_BOMBS} = \left\lfloor \frac{\text{TOTAL\_CELLS}}{10} \right\rfloor + \left\lfloor \frac{\text{TOTAL\_CELLS}}{65} \right\rfloor$$
  - Integrated safety clamping ensures `1 <= NB_BOMBS < TOTAL_CELLS` (when `TOTAL_CELLS >= 2`), guaranteeing a playable, winnable board at any size (115 bombs on the `20x50` board).
- **Victory Celebration & Visual Feedback (`winAnimation`)**:
  - Automatically reveals flags on any remaining unflagged mines when winning via tile clearance, and opens all remaining safe cells (`open = true`, `flag = false`) so empty boxes show their cleared state.
  - Synchronizes both SDL swap buffers and sweeps a diagonal golden wave across the grid using hardware-accelerated blend primitives (`SDL_BLENDMODE_BLEND`).
  - Flashes an emerald green victory pulse over all flagged mines before settling onto the clean final board.
- **Elapsed Game Timer**:
  - Records `SDL_GetTicks()` whenever `S` starts or restarts a match.
  - Dynamically updates the window title in real time during `STATE_RUN` (`Minesweeper 0.1.0 | Time: mm:ss`) using `SDL_WaitEventTimeout`.
  - Reports final completion time in the window title and console upon victory:
    ```text
    Win!!!
    Time elapsed: 00:42 (42 seconds)
    Press 's' to restart the game.
    ```
- **Automatic Victory Detection (`checkWin`)**:
  - Single-pass evaluation after every left-click or flag toggle supporting both win paths:
    - **Tile Clearance**: All safe non-bomb cells are opened.
    - **Bomb Flagging**: Every bomb is accurately flagged with zero false flags.
- **Recursive Cascade / Flood Fill Expansion (`checkCaseAround`)**:
  - Uses `revealCellRecursive()` to open safe tiles and recursively cascade into all unopened, unflagged neighbors whenever adjacent mine count is `0`.
  - Performs only a single `SDL_RenderPresent()` once the entire cascade completes, maximizing rendering efficiency.
- **Flag Marking & Toggle (`toggleFlag`)**:
  - Right-click toggles flag markers on covered tiles.
  - Guards prevent opening flagged cells or flagging already-opened cells.
- **Modular Architecture & Direct Texture Indexing**:
  - `listoftexture_t` aligns `eEmpty = 0` through `eEight = 8` directly with neighbor counts `0..8` for branchless $O(1)$ texture lookup.
  - `case_t` encapsulates per-cell `bomb`, `open`, and `flag` states.
  - Core logic in `src/demineur.c` safely handles `nullptr` renderer/texture pointers so unit tests can execute headlessly.

---

## Controls & Key Bindings

| Input | Action | Effect |
|---|---|---|
| **`S`** | Start / Restart Game | Resets board, places `NB_BOMBS` random mines, starts timer (`STATE_IDLE`, `STATE_LOST`, `STATE_WIN` $\rightarrow$ `STATE_RUN`) |
| **Left Click** | Reveal Cell | Opens covered, unflagged cell (cascades on `0` mines, reveals all mines on detonation) |
| **Right Click** | Toggle Flag | Marks or unmarks an unopened cell with a flag (`flag.bmp` / `case.bmp`) |
| **`Escape`** / **Close** | Quit | Cleanly frees SDL textures, renderer, and window, then exits |

---

## Project Structure

```text
.
├── config.mk                 # Project configuration (binary name, C standard, compiler flags)
├── Makefile                  # Portable build engine (POSIX sh & Windows cmd.exe)
├── compile_commands.json     # Clang compilation database (for clangd & clang-tidy)
├── .clang-format             # Code formatting rules
├── .clang-tidy               # Static analysis rules for modern C
├── LICENSE                   # MIT License
├── README.md                 # Project documentation
│
├── src/                      # C source files
│   ├── main.c                # Main game loop, SDL lifecycle, timer & event dispatcher
│   ├── demineur.c            # Core game logic, flood-fill, win/loss & animations
│   └── README.md
│
├── include/                  # Header files
│   ├── definition.h          # Global constants, bomb scaling macro, states & core types
│   ├── demineur.h            # Documented public gameplay function declarations
│   ├── SDL2/                 # SDL2 library headers
│   └── README.md
│
├── img/                      # Game sprites (BMP format, 35x35 px)
│   ├── bomb.bmp              # Standard mine
│   ├── case.bmp              # Covered tile button
│   ├── empty.bmp             # Empty revealed tile
│   ├── flag.bmp              # Flag marker
│   ├── redbomb.bmp           # Triggered mine
│   └── one.bmp .. eight.bmp  # Surrounding mine counts 1 to 8
│
├── lib/                      # Link libraries (.a, .dll.a)
│   ├── libSDL2.dll.a         # SDL2 import library
│   └── libSDL2main.a         # SDL2 main entry point
│
├── bin/                      # Runtime dependencies copied to output build
│   └── SDL2.dll              # SDL2 Windows runtime DLL
│
├── tests/                    # Unit testing suite
│   ├── test_demineur.c       # Unit tests for grid creation, flags, flood-fill & win logic
│   ├── test_framework.h      # Minimal dependency-free test macros
│   └── README.md
│
└── build/                    # Generated build outputs (ignored by git)
    ├── debug/                # Debug artifacts (-g3 -O0 -DDEBUG)
    │   ├── bin/              # Minesweeper.exe, test_demineur.exe, SDL2.dll, img/
    │   └── obj/              # Object and dependency files
    └── release/              # Release artifacts (-O2 -DNDEBUG -s)
```

---

## Prerequisites & Toolchain

### Windows (MSYS2 UCRT64 — Recommended)

1. Install [MSYS2](https://www.msys2.org/).
2. In the **MSYS2 UCRT64** terminal, install the toolchain:
   ```bash
   pacman -S --needed \
       mingw-w64-ucrt-x86_64-gcc \
       mingw-w64-ucrt-x86_64-gdb \
       mingw-w64-ucrt-x86_64-make \
       mingw-w64-ucrt-x86_64-clang \
       mingw-w64-ucrt-x86_64-clang-tools-extra
   ```
3. Add `C:\msys64\ucrt64\bin` to your system `PATH`.

---

## Building & Running

### Using Make / MinGW32-Make

```bash
# Build in debug mode
mingw32-make

# Run the game
mingw32-make run

# Check version via CLI
mingw32-make run ARGS="--version"

# Build optimized release binary
mingw32-make release

# Clean build artifacts
mingw32-make clean
```

> **Note**: On POSIX shells or when aliased, you can use `make` instead of `mingw32-make`.

### Direct Compilation with GCC

If compiling directly without Make:

```bash
gcc -std=c23 -Wall -Wextra -Wpedantic -Wshadow -Wformat=2 -Wundef \
    -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition \
    -Iinclude src/main.c src/demineur.c -Llib -Wl,--as-needed \
    -Wl,--start-group lib/libSDL2.dll.a lib/libSDL2main.a -Wl,--end-group \
    -lm -o build/debug/bin/Minesweeper.exe
```

---

## Unit Testing

Unit tests reside in [tests/test_demineur.c](tests/test_demineur.c) and leverage [tests/test_framework.h](tests/test_framework.h) to verify core game mechanics headlessly (`renderer = nullptr`, `texture = nullptr`):

- `test_constants_and_macros`: Board dimensions, progressive `NB_BOMBS` bounds, and `listoftexture_t` alignment.
- `test_creation_grid`: Clean grid reset and exact `NB_BOMBS` unique mine placement.
- `test_toggle_flag`: Flag toggling, open-tile protection, and out-of-bounds guards.
- `test_check_case_around_numbered_and_guards`: Single-cell reveal on numbered tiles, flag protection, bomb protection, and boundary guards.
- `test_check_case_around_flood_fill`: Recursive flood-fill cascade stopping cleanly at numbered borders and flags.
- `test_check_win_conditions`: Both win conditions (all bombs flagged vs. all safe tiles opened) and false-flag rejection.
- `test_win_animation_auto_flags`: Automatic flagging of remaining bombs and revealing of remaining safe cells during victory processing.

### Running Tests

```bash
# Via Make
mingw32-make test

# Or directly with GCC
gcc -std=c23 -Wall -Wextra -Wpedantic -Wshadow -Wformat=2 -Wundef \
    -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition \
    -Iinclude -Itests tests/test_demineur.c src/demineur.c -Llib \
    -Wl,--as-needed -Wl,--start-group lib/libSDL2.dll.a lib/libSDL2main.a \
    -Wl,--end-group -lm -o build/debug/bin/test_demineur.exe
./build/debug/bin/test_demineur.exe
```

---

## Assets & Dependencies

The project uses drop-in zero-friction linking:
- **Headers**: Placed in `include/SDL2/` and discovered automatically.
- **Libraries**: `libSDL2.dll.a` and `libSDL2main.a` placed in `lib/` and linked automatically.
- **Runtime DLL**: `bin/SDL2.dll` is automatically deployed alongside the executable in `build/<mode>/bin/`.
- **Sprites**: 13 BMP images residing in `img/` (35x35 pixels each). When launching from the root directory or from `build/<mode>/bin/`, images are resolved relative to the working directory.

---

## Code Quality & Tooling

- **Clang-Format**:
  ```bash
  mingw32-make format        # Format all C sources and headers
  mingw32-make format-check  # Verify formatting compliance
  ```
- **Clang-Tidy**:
  ```bash
  mingw32-make tidy          # Run static analysis
  ```
- **VS Code**:
  - `Ctrl + Shift + B`: Build project
  - `F5`: Debug with GDB

---

## Make Targets Reference

| Target | Description | Example Command |
|---|---|---|
| `all` *(default)* | Build executable in debug mode (`build/debug/bin/`) | `mingw32-make` |
| `release` | Build executable in release mode (`build/release/bin/`) | `mingw32-make release` |
| `run` | Build and launch the game | `mingw32-make run` |
| `test` | Build and execute all unit test suites (`tests/test_*.c`) | `mingw32-make test` |
| `clean` | Remove build directory and compiled objects | `mingw32-make clean` |
| `rebuild` | Clean and rebuild from scratch | `mingw32-make rebuild` |
| `format` | Auto-format source code with clang-format | `mingw32-make format` |
| `format-check` | Verify formatting compliance without modifying files | `mingw32-make format-check` |
| `tidy` | Perform static analysis with clang-tidy | `mingw32-make tidy` |
| `info` | Print active compiler flags, paths, and toolchains | `mingw32-make info` |

---

## License

This project is licensed under the [MIT License](LICENSE).
