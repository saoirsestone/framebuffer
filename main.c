#include <SDL3/SDL.h>
#include "global.h"
#include "spr.h"

static u32 framebuffer[W_WIDTH * W_HEIGHT];

struct sprite S_box[64] = {
	0x0008,
	0x0008,
	B_8x8box
};

/* Draw a pixel in the framebuffer at 2D coordinates x and y */
void put_pixel(u16 x, u16 y, u32 color) {
	if (x < 0 || x >= W_WIDTH || y < 0 || y >= W_HEIGHT) {
		return;
	}
	framebuffer[y * W_WIDTH + x] = color;
}

void line(struct vec2 a, struct vec2 b, u32 colour) {
	int dx = b.x - a.x;
	int dy = b.y - a.y;

	int steps = abs(dx) > abs(dy) ? abs(dx) : abs(dy);

	if (!steps) steps++; //avoid dividing by zero errors!
	f32 xinc = dx / (f32)steps;
	f32 yinc = dy / (f32)steps;

	f32 x = a.x;
	f32 y = a.y;

	for (u16 i = 0; i <= steps; i++) {
		put_pixel(roundf(x), roundf(y), colour);
		x += xinc;
		y += yinc;
	}
}

void tri_unfilled(struct vec2 a, struct vec2 b, struct vec2 c, u32 colour) {
	line(a, b, colour);
	line(b, c, colour);
	line(a, c, colour);
}

void parallelogram_unfilled(struct vec2 a, struct vec2 b, struct vec2 c, struct vec2 d, u32 colour) {
	line(a, b, colour);
	line(b, c, colour);
	line(c, d, colour);
	line(a, d, colour);
}

double signed_triangle_area(struct vec2 a, struct vec2 b, struct vec2 c) {
    return .5*((b.y-a.y)*(b.x+a.x) + (c.y-b.y)*(c.x+b.x) + (a.y-c.y)*(a.x+c.x));
}

void tri_filled(struct vec2 a, struct vec2 b, struct vec2 c, u32 color) {
    int bbminx = fmin(fmin(a.x, b.x), c.x); // bounding box for the triangle
    int bbminy = fmin(fmin(a.y, b.y), c.y); // defined by its top left and bottom right corners
    int bbmaxx = fmax(fmax(a.x, b.x), c.x);
    int bbmaxy = fmax(fmax(a.y, b.y), c.y);
    double total_area = signed_triangle_area(a, b, c);
	struct vec2 current_pixel;

#pragma omp parallel for
    for (current_pixel.x=bbminx; current_pixel.x<=bbmaxx; current_pixel.x++) {
        for (current_pixel.y=bbminy; current_pixel.y<=bbmaxy; current_pixel.y++) {
            double alpha = signed_triangle_area(current_pixel, b, c) / total_area;
            double beta  = signed_triangle_area(current_pixel, c, a) / total_area;
            double gamma = signed_triangle_area(current_pixel, a, b) / total_area;
            if (alpha<0 || beta<0 || gamma<0) continue; // negative barycentric coordinate => the pixel is outside the triangle
            put_pixel(current_pixel.x, current_pixel.y, color);
        }
    }
}


void draw_sprite(u32 x, u32 y, struct sprite sprite) {
	for (u32 i = 0; i < (sprite.width * sprite.height); i++) {
		put_pixel(x + (i % sprite.width), ((int)i / sprite.height) + y, sprite.bitmap[i]);
	}
}

void spinning_tri(struct vec2 pos, f32 scale, f32 rotation){
	struct vec2 origin = {1,1};
	struct vec2 tri_point1;
	tri_point1.x = ((origin.x * cos(rotation) * scale) - (origin.y * sin(rotation) * scale));
	tri_point1.y = ((origin.x * sin(rotation) * scale) + (origin.y * cos(rotation) * scale));

	tri_point1.x += pos.x / 2;
	tri_point1.y += pos.y / 2;

	struct vec2 tri_point2;
	tri_point2.x = ((origin.x * cos(rotation+90) * scale) - (origin.y * sin(rotation+90) * scale));
	tri_point2.y = ((origin.x * sin(rotation+90) * scale) + (origin.y * cos(rotation+90) * scale));

	tri_point2.x += pos.x / 2;
	tri_point2.y += pos.y / 2;

	struct vec2 tri_point3;
	tri_point3.x = ((origin.x * cos(rotation+180) * scale) - (origin.y * sin(rotation+180) * scale));
	tri_point3.y = ((origin.x * sin(rotation+180) * scale) + (origin.y * cos(rotation+180) * scale));

	tri_point3.x += pos.x / 2;
	tri_point3.y += pos.y / 2;
		
	tri_filled(tri_point1, tri_point2, tri_point3, C_RED);
}

/* Clear the entire framebuffer with a unique color */
void clear(u32 color) {
	for (u32 i = 0; i < W_WIDTH * W_HEIGHT; i++) {
		framebuffer[i] = color;
	}
}

/* Main function */
int main(void) {
	SDL_Window *window;
	SDL_Renderer *renderer;
	SDL_Texture *texture;
	SDL_Event event;

	const f64 target_frame = 1.0 / 60.0;

	if (!SDL_Init(SDL_INIT_VIDEO)) {
		fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
		return EXIT_FAILURE;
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
		return EXIT_FAILURE;
	}

	renderer = SDL_CreateRenderer(
		window,
		NULL
	);

	if (renderer == NULL) {
		fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());

		SDL_DestroyWindow(window);
		SDL_Quit();

		return EXIT_FAILURE;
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

		return EXIT_FAILURE;
	}

	u32 is_running = 1;
	f32 rotation = 0;
	struct vec2 tri_pos = {-100, 200};

	/* Frame loop */
	while (is_running) {
		u64 start = SDL_GetPerformanceCounter();

		/* Poll events */
		while (SDL_PollEvent(&event)) {
			if (event.type == SDL_EVENT_QUIT) {
				is_running = false;
			}
		}

		/* Start drawing */
		clear(0x00000000);

		spinning_tri(tri_pos, 30, rotation);

		if (rotation == 361) {
			rotation = 0;
		} else {
			rotation += 0.01;
		}

		tri_pos.y = (sin(rotation *2) * 100) + W_HEIGHT;

		if (tri_pos.x == 750) {
			tri_pos.x = -100;
		} else {
			tri_pos.x++;
		}

		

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
		if (elapsed < target_frame) {
			SDL_Delay((u32)((target_frame - elapsed) * 1000.0));
		}
	}

	/* Free all the SDL resources we created */
	SDL_DestroyTexture(texture);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();

	return EXIT_SUCCESS;
}
