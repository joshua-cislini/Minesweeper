# Minesweeper (Démineur) - SDL2

A classic **Minesweeper** game written in C23 using **SDL2** for Windows, developed for the **Informatique de base** curriculum (HEIA-FR / HES-SO).

## Features

- **20×50 Grid** with 115 mines (configurable in `include/definition.h`)
- **Flood-Fill Reveal** that automatically clears connected empty tiles
- **Flag Marking** to mark suspected mines
- **Live Timer** displayed in the window title
- **Win/Loss Detection** with a victory animation

## Controls

| Input | Action |
|---|---|
| `S` | Start or restart the game |
| Left Click | Reveal a cell |
| Right Click | Toggle a flag |
| `Esc` / Close | Quit |

## Prerequisites (Windows)

1. Install [MSYS2](https://www.msys2.org/).
2. In the **MSYS2 UCRT64** terminal, install the toolchain:
   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-make
   ```
3. Add `C:\msys64\ucrt64\bin` to your system `PATH`.

## Building & Running

```bash
mingw32-make          # Build debug executable
mingw32-make run      # Build and run the game
mingw32-make release  # Build optimized release executable
mingw32-make clean    # Remove build artifacts
```

## Project Structure

- `src/` — Game source files (`main.c`, `demineur.c`)
- `include/` — Header files and SDL2 headers
- `img/` — BMP sprites (35×35 px)
- `lib/` & `bin/` — SDL2 libraries and runtime DLL
- `Makefile` & `config.mk` — Build configuration

## License

This project is licensed under the [MIT License](LICENSE).
