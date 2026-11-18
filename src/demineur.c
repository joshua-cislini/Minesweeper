/**
 * @file demineur.c
 * @brief Implementation of Minesweeper gameplay logic, flood-fill cascade,
 *        win/loss detection, and SDL2 tile/animation rendering.
 */

#include "demineur.h"
#include <stdlib.h>

/* --- Internal Helpers ---------------------------------------------------- */

/**
 * @brief Checks whether grid coordinates `(x, y)` fall inside the board bounds.
 */
static bool isWithinBounds(int x, int y) {
	return (bool)((x >= 0 && x < MAX_COLUMN && y >= 0 && y < MAX_LINE) != 0);
}

/**
 * @brief Counts mines in the 8 cells surrounding `(x, y)`.
 *
 * Performs strict boundary checks (*effets de bords*) so edge and corner cells
 * never read outside `grid`.
 */
static int countNeighborBombs(const case_t grid[MAX_LINE][MAX_COLUMN], int x, int y) {
	int bomb_count = 0;
	for(int dy = -1; dy <= 1; dy++) {
		for(int dx = -1; dx <= 1; dx++) {
			if(dx == 0 && dy == 0) {
				continue;
			}
			int nx = x + dx;
			int ny = y + dy;
			if(isWithinBounds(nx, ny) && grid[ny][nx].bomb) {
				bomb_count++;
			}
		}
	}
	return bomb_count;
}

/**
 * @brief Blits a single sprite texture at grid cell `(x, y)`.
 *
 * Safely no-ops if `renderer` or `tex` is `nullptr` (supporting headless tests).
 */
static void drawTile(SDL_Renderer *renderer, SDL_Texture *tex, int x, int y) {
	if(renderer == nullptr || tex == nullptr) {
		return;
	}

	SDL_Rect rect = {x * CASE_WIDTH, y * CASE_HEIGHT, CASE_WIDTH, CASE_HEIGHT};
	SDL_QueryTexture(tex, nullptr, nullptr, &rect.w, &rect.h);
	SDL_RenderCopy(renderer, tex, nullptr, &rect);
}

/**
 * @brief Renders a single cell `(x, y)` according to its current `case_t` state.
 */
static void renderCell(SDL_Renderer *renderer, SDL_Texture **texture, const case_t grid[MAX_LINE][MAX_COLUMN], int x, int y) {
	if(!isWithinBounds(x, y) || renderer == nullptr || texture == nullptr) {
		return;
	}

	SDL_Texture *tex = nullptr;
	if(grid[y][x].open) {
		if(grid[y][x].bomb) {
			tex = texture[eBomb];
		} else {
			/* eEmpty (0) through eEight (8) map directly to neighbor counts 0..8. */
			int bomb_count = countNeighborBombs(grid, x, y);
			tex = texture[bomb_count];
		}
	} else if(grid[y][x].flag) {
		tex = texture[eFlag];
	} else {
		tex = texture[eCase];
	}

	drawTile(renderer, tex, x, y);
}

/**
 * @brief Redraws every cell on the board into the active backbuffer.
 */
static void renderBoard(SDL_Renderer *renderer, SDL_Texture **texture, const case_t grid[MAX_LINE][MAX_COLUMN]) {
	if(renderer == nullptr || texture == nullptr) {
		return;
	}

	for(int row = 0; row < MAX_LINE; row++) {
		for(int col = 0; col < MAX_COLUMN; col++) {
			renderCell(renderer, texture, grid, col, row);
		}
	}
}

/**
 * @brief Recursively opens cell `(x, y)` and empty neighbors without presenting.
 *
 * Calling this helper instead of presenting on every recursive step ensures that
 * a large flood-fill triggers only a single `SDL_RenderPresent` at the top level.
 *
 * @return `true` if at least one cell was opened, `false` otherwise.
 */
static bool revealCellRecursive(SDL_Renderer *renderer, SDL_Texture **texture, case_t grid[MAX_LINE][MAX_COLUMN], int x, int y) {
	if(!isWithinBounds(x, y)) {
		return false;
	}

	/* Protect flagged, already-opened, and mine cells from opening. */
	if(grid[y][x].flag || grid[y][x].open || grid[y][x].bomb) {
		return false;
	}

	grid[y][x].open = true;

	int bomb_count = countNeighborBombs(grid, x, y);
	if(renderer != nullptr && texture != nullptr) {
		/* Direct O(1) lookup: eEmpty == 0 .. eEight == 8. */
		drawTile(renderer, texture[bomb_count], x, y);
	}

	/* Cascade only when no adjacent mines exist; stop at numbered borders. */
	if(bomb_count == 0) {
		for(int dy = -1; dy <= 1; dy++) {
			for(int dx = -1; dx <= 1; dx++) {
				if(dx == 0 && dy == 0) {
					continue;
				}
				int nx = x + dx;
				int ny = y + dy;
				if(isWithinBounds(nx, ny) && !grid[ny][nx].open && !grid[ny][nx].flag) {
					revealCellRecursive(renderer, texture, grid, nx, ny);
				}
			}
		}
	}

	return true;
}

/* --- Public Gameplay Functions ------------------------------------------- */

void creationGrid(SDL_Renderer *renderer, SDL_Texture **texture, case_t grid[MAX_LINE][MAX_COLUMN]) {
	/* Reset every cell to its initial closed, unflagged, mine-free state. */
	for(int row = 0; row < MAX_LINE; row++) {
		for(int col = 0; col < MAX_COLUMN; col++) {
			grid[row][col].bomb = false;
			grid[row][col].open = false;
			grid[row][col].flag = false;
		}
	}

	/* Randomly place exactly NB_BOMBS unique mines (macro guarantees valid bounds). */
	for(int bombs_placed = 0; bombs_placed < NB_BOMBS;) {
		int row = rand() % MAX_LINE;
		int col = rand() % MAX_COLUMN;

		if(!grid[row][col].bomb) {
			grid[row][col].bomb = true;
			bombs_placed++;
		}
	}

	/* Draw the covered grid once if a graphics context is available. */
	if(renderer != nullptr && texture != nullptr) {
		for(int row = 0; row < MAX_LINE; row++) {
			for(int col = 0; col < MAX_COLUMN; col++) {
				drawTile(renderer, texture[eCase], col, row);
			}
		}
		SDL_RenderPresent(renderer);
	}
}

void showBomb(SDL_Renderer *renderer, SDL_Texture **texture, case_t grid[MAX_LINE][MAX_COLUMN], int x, int y) {
	if(renderer == nullptr || texture == nullptr) {
		return;
	}

	/* Highlight the detonated mine at (x, y) in red and reveal all other mines. */
	for(int row = 0; row < MAX_LINE; row++) {
		for(int col = 0; col < MAX_COLUMN; col++) {
			if(grid[row][col].bomb) {
				SDL_Texture *tex = (row == y && col == x) ? texture[eRedbomb] : texture[eBomb];
				drawTile(renderer, tex, col, row);
			}
		}
	}
	SDL_RenderPresent(renderer);
}

void checkCaseAround(SDL_Renderer *renderer, SDL_Texture **texture, case_t grid[MAX_LINE][MAX_COLUMN], int x, int y) {
	bool revealed = revealCellRecursive(renderer, texture, grid, x, y);
	if(revealed && renderer != nullptr) {
		SDL_RenderPresent(renderer);
	}
}

void toggleFlag(SDL_Renderer *renderer, SDL_Texture **texture, case_t grid[MAX_LINE][MAX_COLUMN], int x, int y) {
	if(!isWithinBounds(x, y)) {
		return;
	}

	/* Already opened cells cannot be flagged or unflagged. */
	if(grid[y][x].open) {
		return;
	}

	grid[y][x].flag = (bool)!grid[y][x].flag;

	if(renderer != nullptr && texture != nullptr) {
		SDL_Texture *tex = nullptr;
		if(grid[y][x].flag) {
			tex = texture[eFlag];
		} else {
			tex = texture[eCase];
		}
		drawTile(renderer, tex, x, y);
		SDL_RenderPresent(renderer);
	}
}

bool checkWin(case_t grid[MAX_LINE][MAX_COLUMN]) {
	bool all_non_bombs_open = true;
	bool all_bombs_flagged = true;
	int flag_count = 0;
	int bomb_count = 0;

	/* Single-pass evaluation of both Minesweeper victory conditions. */
	for(int row = 0; row < MAX_LINE; row++) {
		for(int col = 0; col < MAX_COLUMN; col++) {
			if(grid[row][col].flag) {
				flag_count++;
			}
			if(grid[row][col].bomb) {
				bomb_count++;
				if(!grid[row][col].flag) {
					all_bombs_flagged = false;
				}
			} else if(!grid[row][col].open) {
				all_non_bombs_open = false;
			}
		}
	}

	bool flagged_win = (bool)((all_bombs_flagged && (flag_count == bomb_count)) != 0);
	return (bool)((flagged_win || all_non_bombs_open) != 0);
}

void winAnimation(SDL_Renderer *renderer, SDL_Texture **texture, case_t grid[MAX_LINE][MAX_COLUMN]) {
	/* 1. Auto-flag any remaining unflagged mines (useful when winning by clearing tiles). */
	for(int row = 0; row < MAX_LINE; row++) {
		for(int col = 0; col < MAX_COLUMN; col++) {
			if(grid[row][col].bomb && !grid[row][col].flag) {
				grid[row][col].flag = true;
				if(renderer != nullptr && texture != nullptr) {
					renderCell(renderer, texture, grid, col, row);
					SDL_RenderPresent(renderer);
					SDL_Delay(40);
				}
			}
		}
	}

	/* Reveal all remaining unopened safe cells so empty boxes show their cleared state. */
	for(int row = 0; row < MAX_LINE; row++) {
		for(int col = 0; col < MAX_COLUMN; col++) {
			if(!grid[row][col].bomb && !grid[row][col].open) {
				grid[row][col].open = true;
				grid[row][col].flag = false;
			}
		}
	}

	/* Skip visual effects in headless test mode. */
	if(renderer == nullptr || texture == nullptr) {
		return;
	}

	/* Ensure the entire board is synchronized across swap buffers before animating. */
	renderBoard(renderer, texture, grid);
	SDL_RenderPresent(renderer);
	SDL_Delay(50);

	/* 2. Sweep a diagonal golden light wave across the grid. */
	SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
	for(int diag = 0; diag < MAX_LINE + MAX_COLUMN - 1; diag++) {
		SDL_SetRenderDrawColor(renderer, 255, 215, 0, 140);
		for(int row = 0; row < MAX_LINE; row++) {
			int col = diag - row;
			if(col >= 0 && col < MAX_COLUMN) {
				SDL_Rect rect = {col * CASE_WIDTH, row * CASE_HEIGHT, CASE_WIDTH, CASE_HEIGHT};
				SDL_RenderFillRect(renderer, &rect);
			}
		}
		SDL_RenderPresent(renderer);
		SDL_Delay(35);

		/* Restore the original tiles along this diagonal before advancing. */
		for(int row = 0; row < MAX_LINE; row++) {
			int col = diag - row;
			if(col >= 0 && col < MAX_COLUMN) {
				renderCell(renderer, texture, grid, col, row);
			}
		}
	}

	/* 3. Flash an emerald victory highlight over all flagged mines. */
	SDL_SetRenderDrawColor(renderer, 50, 205, 50, 160);
	for(int row = 0; row < MAX_LINE; row++) {
		for(int col = 0; col < MAX_COLUMN; col++) {
			if(grid[row][col].flag) {
				SDL_Rect rect = {col * CASE_WIDTH, row * CASE_HEIGHT, CASE_WIDTH, CASE_HEIGHT};
				SDL_RenderFillRect(renderer, &rect);
			}
		}
	}
	SDL_RenderPresent(renderer);
	SDL_Delay(180);

	/* 4. Present the clean, settled victory board. */
	renderBoard(renderer, texture, grid);
	SDL_RenderPresent(renderer);
}
