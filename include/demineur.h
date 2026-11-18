/**
 * @file demineur.h
 * @brief Core Minesweeper gameplay, board rendering, and win/loss routines.
 */

#ifndef DEMINEUR_H
#define DEMINEUR_H

#include "definition.h"
#include <SDL2/SDL.h>

/**
 * @brief Initializes the game board with covered cells and randomly places `NB_BOMBS` mines.
 *
 * Resets `bomb`, `open`, and `flag` states for every cell, places mines without
 * overlap, and renders the covered grid when `renderer` and `texture` are non-null.
 *
 * @param renderer Active SDL renderer (may be `nullptr` for headless tests).
 * @param texture  Array of `eNberOfTexture` loaded sprite textures (may be `nullptr` for headless tests).
 * @param grid     2D board array of `case_t` cells to initialize.
 */
void creationGrid(SDL_Renderer *renderer, SDL_Texture **texture, case_t grid[MAX_LINE][MAX_COLUMN]);

/**
 * @brief Reveals all mines upon losing the game.
 *
 * Draws the clicked mine at `(x, y)` with `eRedbomb` and all remaining mines
 * with `eBomb`, then presents the updated frame.
 *
 * @param renderer Active SDL renderer.
 * @param texture  Array of `eNberOfTexture` loaded sprite textures.
 * @param grid     2D board array containing mine placements.
 * @param x        Column index (0-based) of the detonated mine.
 * @param y        Row index (0-based) of the detonated mine.
 */
void showBomb(SDL_Renderer *renderer, SDL_Texture **texture, case_t grid[MAX_LINE][MAX_COLUMN], int x, int y);

/**
 * @brief Opens a safe cell at `(x, y)` and recursively cascades across empty neighbors.
 *
 * Ignores out-of-bounds, already-opened, flagged, or bomb cells. Counts neighboring
 * bombs, updates `open` state, renders the corresponding digit or empty sprite,
 * and recursively opens surrounding cells when the neighbor bomb count is 0.
 *
 * @param renderer Active SDL renderer (may be `nullptr` for headless tests).
 * @param texture  Array of `eNberOfTexture` loaded sprite textures (may be `nullptr` for headless tests).
 * @param grid     2D board array.
 * @param x        Column index (0-based) of the target cell.
 * @param y        Row index (0-based) of the target cell.
 */
void checkCaseAround(SDL_Renderer *renderer, SDL_Texture **texture, case_t grid[MAX_LINE][MAX_COLUMN], int x, int y);

/**
 * @brief Toggles a flag marker on an unopened cell at `(x, y)`.
 *
 * Does nothing if `(x, y)` is out of bounds or already opened. Otherwise flips
 * `flag` and renders either `eFlag` or `eCase` when `renderer` and `texture`
 * are non-null.
 *
 * @param renderer Active SDL renderer (may be `nullptr` for headless tests).
 * @param texture  Array of `eNberOfTexture` loaded sprite textures (may be `nullptr` for headless tests).
 * @param grid     2D board array.
 * @param x        Column index (0-based) of the target cell.
 * @param y        Row index (0-based) of the target cell.
 */
void toggleFlag(SDL_Renderer *renderer, SDL_Texture **texture, case_t grid[MAX_LINE][MAX_COLUMN], int x, int y);

/**
 * @brief Evaluates whether either Minesweeper victory condition is satisfied.
 *
 * Victory is achieved when either:
 * 1. Every safe (non-bomb) cell has been opened, OR
 * 2. Every bomb is flagged and no non-bomb cells are falsely flagged.
 *
 * @param grid 2D board array to inspect.
 * @return `true` if the player has won, `false` otherwise.
 */
bool checkWin(case_t grid[MAX_LINE][MAX_COLUMN]);

/**
 * @brief Marks any remaining unflagged mines, reveals remaining safe cells, and runs the victory animation.
 *
 * Always marks all unflagged bombs with `flag = true` and opens all remaining
 * non-bomb cells (`open = true`, `flag = false`) so empty boxes render in their
 * cleared state. When `renderer` and `texture` are non-null, animates sequential
 * flagging, sweeps a diagonal golden ripple across the board, pulses all flags
 * in emerald green, and renders the final clean board state.
 *
 * @param renderer Active SDL renderer (may be `nullptr` for headless tests).
 * @param texture  Array of `eNberOfTexture` loaded sprite textures (may be `nullptr` for headless tests).
 * @param grid     2D board array.
 */
void winAnimation(SDL_Renderer *renderer, SDL_Texture **texture, case_t grid[MAX_LINE][MAX_COLUMN]);

#endif // DEMINEUR_H
