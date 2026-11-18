/**
 * @file main.c
 * @brief Application entry point, SDL2 lifecycle management, event loop, and timer display.
 */

#include "definition.h"
#include "demineur.h"

#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Injected by the Makefile from config.mk; fallbacks keep standalone builds happy. */
#ifndef PROJECT_NAME
#define PROJECT_NAME "Minesweeper"
#endif
#ifndef PROJECT_VERSION
#define PROJECT_VERSION "0.1.1"
#endif

/** Paths to all BMP tile textures indexed by `listoftexture_t`. */
static const char *const texture_files[eNberOfTexture] = {
		[eEmpty] = "img\\empty.bmp",
		[eOne] = "img\\one.bmp",
		[eTwo] = "img\\two.bmp",
		[eThree] = "img\\three.bmp",
		[eFour] = "img\\four.bmp",
		[eFive] = "img\\five.bmp",
		[eSix] = "img\\six.bmp",
		[eSeven] = "img\\seven.bmp",
		[eEight] = "img\\eight.bmp",
		[eCase] = "img\\case.bmp",
		[eFlag] = "img\\flag.bmp",
		[eBomb] = "img\\bomb.bmp",
		[eRedbomb] = "img\\redbomb.bmp",
};

/**
 * @brief Updates the SDL window title with the project name, status, and optional `mm:ss` timer.
 *
 * @param window          Active SDL window.
 * @param status          Short status text (e.g. `"Time"`, `"WINNER! Time"`, `"Game Over"`).
 * @param elapsed_seconds Non-negative elapsed time in seconds.
 */
static void updateWindowTitle(SDL_Window *window, const char *status, int elapsed_seconds) {
	char title[128];
	int mins = elapsed_seconds / 60;
	int secs = elapsed_seconds % 60;
	(void)snprintf(title, sizeof(title), "%s %s | %s: %02d:%02d", PROJECT_NAME, PROJECT_VERSION, status, mins, secs);
	SDL_SetWindowTitle(window, title);
}

/**
 * @brief Handles game transition and celebratory presentation when the player wins.
 */
static void handleVictory(SDL_Window *window, SDL_Renderer *renderer, SDL_Texture **textures, case_t grid[MAX_LINE][MAX_COLUMN], Uint32 start_ticks, int *state) {
	*state = STATE_WIN;

	int total_sec = (int)((SDL_GetTicks() - start_ticks) / 1000);
	int mins = total_sec / 60;
	int secs = total_sec % 60;

	updateWindowTitle(window, "WINNER! Time", total_sec);
	printf("Win!!!\nTime elapsed : % 02d : % 02d(% d seconds)\nPress 's' to restart the game.\n", mins, secs, total_sec);

	winAnimation(renderer, textures, grid);
}

int main(int argc, char *argv[]) {
	/* Support `--version` CLI query without initializing a GUI window. */
	if(argc > 1 && strcmp(argv[1], "--version") == 0) {
		printf("%s %s\n", PROJECT_NAME, PROJECT_VERSION);
		return EXIT_SUCCESS;
	}

	/* Seed PRNG once for randomized mine placement. */
	srand((unsigned int)time(nullptr));

	case_t grid[MAX_LINE][MAX_COLUMN] = {};
	int state = STATE_IDLE;
	Uint32 start_ticks = 0;
	int last_sec = -1;

	/* Initialize SDL video subsystem. */
	if(SDL_Init(SDL_INIT_VIDEO) < 0) {
		printf("SDL could not initialize! SDL_Error: %s\n", SDL_GetError());
		return EXIT_FAILURE;
	}

	/* Create centered application window sized to the configured grid. */
	SDL_Window *window = SDL_CreateWindow(PROJECT_NAME " " PROJECT_VERSION, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_SHOWN);
	if(window == nullptr) {
		printf("Window could not be created! SDL_Error: %s\n", SDL_GetError());
		SDL_Quit();
		return EXIT_FAILURE;
	}
	updateWindowTitle(window, "Press 'S' to start", -1);

	/* Create hardware-accelerated 2D renderer. */
	SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
	if(renderer == nullptr) {
		printf("Renderer could not be created! SDL_Error: %s\n", SDL_GetError());
		SDL_DestroyWindow(window);
		SDL_Quit();
		return EXIT_FAILURE;
	}

	/* Batch-load all BMP sprites into GPU textures and free staging surfaces. */
	SDL_Texture *textures[eNberOfTexture] = {nullptr};
	for(int i = 0; i < eNberOfTexture; i++) {
		SDL_Surface *surface = SDL_LoadBMP(texture_files[i]);
		if(surface == nullptr) {
			printf("Unable to load image %s! SDL_Error: %s\n", texture_files[i], SDL_GetError());
		} else {
			textures[i] = SDL_CreateTextureFromSurface(renderer, surface);
			SDL_FreeSurface(surface);
		}
	}

	/* Main event loop: polls with 100ms timeout to keep the title timer ticking smoothly. */
	SDL_Event event;
	while(true) {
		int has_event = SDL_WaitEventTimeout(&event, 100);

		/* Refresh the live elapsed timer in the window title once per second while playing. */
		if(state == STATE_RUN) {
			int total_sec = (int)((SDL_GetTicks() - start_ticks) / 1000);
			if(total_sec != last_sec) {
				last_sec = total_sec;
				updateWindowTitle(window, "Time", total_sec);
			}
		}

		if(has_event == 0) continue;

		/* Exit cleanly when the window is closed or Escape is pressed. */
		if(event.type == SDL_QUIT || (event.type == SDL_KEYDOWN && event.key.keysym.scancode == SDL_SCANCODE_ESCAPE)) break;

		/* Handle mouse interactions during active gameplay. */
		if(event.type == SDL_MOUSEBUTTONDOWN && state == STATE_RUN) {
			int col = event.button.x / CASE_WIDTH;
			int line = event.button.y / CASE_HEIGHT;

			if(col >= 0 && col < MAX_COLUMN && line >= 0 && line < MAX_LINE) {
				if(event.button.button == SDL_BUTTON_LEFT) {
					/* Ignore clicks on flagged or already-opened cells. */
					if(!grid[line][col].flag && !grid[line][col].open) {
						if(grid[line][col].bomb) {
							showBomb(renderer, textures, grid, col, line);
							state = STATE_LOST;
							int total_sec = (int)((SDL_GetTicks() - start_ticks) / 1000);
							updateWindowTitle(window, "Game Over", total_sec);
							printf("GAME OVER!!!\n");
							printf("Press 's' to restart the game\n");
						} else {
							checkCaseAround(renderer, textures, grid, col, line);
							if(checkWin(grid)) {
								handleVictory(window, renderer, textures, grid, start_ticks, &state);
							}
						}
					}
				} else if(event.button.button == SDL_BUTTON_RIGHT) {
					toggleFlag(renderer, textures, grid, col, line);
					if(checkWin(grid)) {
						handleVictory(window, renderer, textures, grid, start_ticks, &state);
					}
				}
			}
		}

		/* Handle 'S' key to start or restart the game from Idle, Lost, or Won states. */
		if(event.type == SDL_KEYDOWN && event.key.keysym.scancode == SDL_SCANCODE_S) {
			if(state == STATE_IDLE || state == STATE_LOST || state == STATE_WIN) {
				printf("Start\n");
				creationGrid(renderer, textures, grid);
				state = STATE_RUN;
				start_ticks = SDL_GetTicks();
				last_sec = -1;
				updateWindowTitle(window, "Time", 0);
			}
		}
	}

	/* Cleanly release all SDL textures, renderer, window, and subsystems. */
	for(int i = 0; i < eNberOfTexture; i++) {
		if(textures[i] != nullptr) {
			SDL_DestroyTexture(textures[i]);
		}
	}

	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();

	return EXIT_SUCCESS;
}
