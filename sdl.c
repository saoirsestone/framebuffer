#include <SDL3/SDL.h> 
#include "global.h"

#define SDL_HINT_FRAMEBUFFER_ACCELERATION "SDL_FRAMEBUFFER_ACCELERATION"

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static SDL_Event event;

void sdl_init() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
		fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
		exit(EXIT_FAILURE);
	}

	window = SDL_CreateWindow(
		W_TITLE,
		W_WIDTH * W_SCALE,
		W_HEIGHT * W_SCALE,
		0
	);

	if (window == NULL) {
		fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
		SDL_Quit();
		exit(EXIT_FAILURE);
	}

	renderer = SDL_CreateRenderer(
		window,
		NULL
	);

	if (renderer == NULL) {
		fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());

		SDL_DestroyWindow(window);
		SDL_Quit();

		exit(EXIT_FAILURE);
	}

	texture = SDL_CreateTexture(
		renderer,
		SDL_PIXELFORMAT_XRGB8888,
		SDL_TEXTUREACCESS_STREAMING,
		W_WIDTH,
		W_HEIGHT
	);

	SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);

	if (texture == NULL) {
		fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError());

		SDL_DestroyRenderer(renderer);
		SDL_DestroyWindow(window);
		SDL_Quit();

		exit(EXIT_FAILURE);
	}
}

void sdl_pollInput() {
    /* Poll events */
	while (SDL_PollEvent(&event)) {
		if (event.type == SDL_EVENT_QUIT) {
			is_running = false;
		}
	}
}

void sdl_update(u32 *framebuffer, u64 start) {
    /* Copy contents of the framebuffer to our SDL texture */
	SDL_UpdateTexture(
		texture,
		NULL,
		framebuffer,
		W_WIDTH * sizeof(u32)
	);

    /* Render texture and display the renderer */
	SDL_RenderClear(renderer);
	SDL_RenderTexture(renderer, texture, NULL, NULL);
	SDL_RenderPresent(renderer);

    u64 end = SDL_GetPerformanceCounter();

	f64 elapsed = (f64)(end - start) / (f64)SDL_GetPerformanceFrequency();

	/* Cap the framerate to 60 FPS (16 milliseconds each frame) */
	if (elapsed < W_FRAMERATE) {
		SDL_Delay((u32)((W_FRAMERATE - elapsed) * 1000.0));
	}
}

void sdl_exit() {
    SDL_DestroyTexture(texture);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();
}