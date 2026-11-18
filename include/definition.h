/**
 * @file definition.h
 * @brief Global constants, board configuration, game states, and core types for Minesweeper.
 */

#ifndef DEFINITION_H
#define DEFINITION_H

/**
 * Prevent SDL2 from redefining `main()` to `SDL_main`, ensuring both the
 * application (`src/main.c`) and standalone unit tests (`tests/test_*.c`)
 * link cleanly with standard `main()` signatures.
 */
#ifndef SDL_MAIN_HANDLED
#define SDL_MAIN_HANDLED
#endif

/* --- Grid & Window Dimensions -------------------------------------------- */

#define MAX_LINE 5	 // Number of rows in the game grid.
#define MAX_COLUMN 5 // Number of columns in the game grid.

#define CASE_WIDTH 35  // Width of a single grid tile in pixels.
#define CASE_HEIGHT 35 // Height of a single grid tile in pixels.

#define WINDOW_WIDTH (MAX_COLUMN * CASE_WIDTH) // Total SDL window width in pixels.
#define WINDOW_HEIGHT (MAX_LINE * CASE_HEIGHT) // Total SDL window height in pixels.

/* --- Progressive Bomb Scaling & Safety Clamping -------------------------- */

/* Total number of cells on the game board. */
#define TOTAL_CELLS ((MAX_LINE) * (MAX_COLUMN))

/**
 * Unclamped progressive mine count:
 * - Base 10% mine density (`TOTAL_CELLS / 10`)
 * - Progressive difficulty bonus (+1 bomb per 65 cells)
 */
#define RAW_NB_BOMBS (((TOTAL_CELLS) / 10) + ((TOTAL_CELLS) / 65))

/**
 * Clamped number of mines placed on the board.
 * Guarantees at least 1 bomb (when `TOTAL_CELLS >= 2`) and strictly fewer than
 * `TOTAL_CELLS` so at least one safe cell always remains openable.
 */
#define NB_BOMBS ((TOTAL_CELLS) <= 1 ? 0 : (RAW_NB_BOMBS) < 1 ? 1 \
															  : ((RAW_NB_BOMBS) >= (TOTAL_CELLS) ? ((TOTAL_CELLS) - 1) : (RAW_NB_BOMBS)))

/* --- Game State Machine Constants ---------------------------------------- */

#define STATE_IDLE 0 // Waiting for the player to press 'S' to begin.
#define STATE_RUN 1	 // Active game session in progress.
#define STATE_WIN 2	 // Player uncovered all safe cells or flagged all mines.
#define STATE_LOST 3 // Player detonated a mine.

/* --- Texture Enumeration & Cell Structure -------------------------------- */

/**
 * @brief Indices for the loaded BMP sprite array.
 *
 * Notice that `eEmpty` (0) through `eEight` (8) intentionally align with
 * neighbor bomb counts `0..8` to enable O(1) direct array indexing without
 * conditional branching.
 */
typedef enum {
	eEmpty = 0,		// Revealed empty cell with 0 adjacent mines.
	eOne,			// Revealed cell with 1 adjacent mine.
	eTwo,			// Revealed cell with 2 adjacent mines.
	eThree,			// Revealed cell with 3 adjacent mines.
	eFour,			// Revealed cell with 4 adjacent mines.
	eFive,			// Revealed cell with 5 adjacent mines.
	eSix,			// Revealed cell with 6 adjacent mines.
	eSeven,			// Revealed cell with 7 adjacent mines.
	eEight,			// Revealed cell with 8 adjacent mines.
	eCase,			// Unopened covered cell button.
	eFlag,			// Flagged cell marker.
	eBomb,			// Unclicked mine revealed on game over.
	eRedbomb,		// Detonated mine clicked by the player.
	eNberOfTexture, // Total count of textures in the sprite sheet.
} listoftexture_t;

/**
 * @brief State flags for a single cell in the Minesweeper grid.
 */
typedef struct {
	bool bomb; // True if this cell hides a mine.
	bool open; // True if this cell has been uncovered by the player or cascade.
	bool flag; // True if this cell is currently marked with a flag.
} case_t;

#endif // DEFINITION_H
