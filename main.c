#include "global.h"
#include "spr.h"
#include "sdl.c"

static u32 framebuffer[W_WIDTH * W_HEIGHT];

struct sprite S_box = {
	0x0008,
	0x0008,
	B_8x8smile
};

f32 lerp(f32 a, f32 b, f32 t) {
	return a + ((b - a) * t);
}

/* Draw a pixel in the framebuffer at 2D coordinates x and y */
void put_pixel(u16 x, u16 y, u32 color) {
	if (x < 0 || x >= W_WIDTH || y < 0 || y >= W_HEIGHT) { return; }
	framebuffer[y * W_WIDTH + x] = color;
}

void line(struct vec2 a, struct vec2 b, u32 colour) {
	u32 dx = b.x - a.x;
	u32 dy = b.y - a.y;

	u32 steps = abs(dx) > abs(dy) ? abs(dx) : abs(dy);

	if (!steps) steps++; //avoid dividing by zero errors!
	f32 xinc = dx / (f32)steps;
	f32 yinc = dy / (f32)steps;

	f32 x = a.x;
	f32 y = a.y;

	for (u16 i = 0; i <= steps; i++) {
		put_pixel(SDL_roundf(x), SDL_roundf(y), colour);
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
    b32 bbminx = SDL_min(SDL_min(a.x, b.x), c.x); // bounding box for the triangle
    b32 bbminy = SDL_min(SDL_min(a.y, b.y), c.y); // defined by its top left and bottom right corners
    b32 bbmaxx = SDL_max(SDL_max(a.x, b.x), c.x);
    b32 bbmaxy = SDL_max(SDL_max(a.y, b.y), c.y);
    f64 total_area = signed_triangle_area(a, b, c);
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
		if (sprite.bitmap[i] != C_TRANS) {
			put_pixel(
				x + (u32)(i % sprite.width ),
				y + (u32)(i / sprite.height), 
				sprite.bitmap[i]
			);
		}
	}
}

void draw_dotted_spread_sprite(u32 x, u32 y, f32 sx, f32 sy, struct sprite sprite) {
	for (u32 i = 0; i < (sprite.width * sprite.height); i++) {
		if (sprite.bitmap[i] != C_TRANS) {
			put_pixel(
				x + (u32)((i % sprite.width ) * sx),
				y + (u32)((i / sprite.height) * sy),
				sprite.bitmap[i]
			);
		}
	}
}

void draw_scaled_sprite(u32 px, u32 py, f32 sx, f32 sy, u32 rotation, struct sprite sprite) {
	for (u32 i = 0; i < (sprite.width * sprite.height); i++) {
		if ((sprite.bitmap[i] == C_TRANS)) { continue; }
		for (u32 j = 0; j < (sx * sy * 1.25); j++) {	// 1.25 helps with stray pixels at the end
				f32 x = px + SDL_ceilf((i % sprite.width ) * sx) + (j % (u32)SDL_ceilf (sx));
				f32 y = py + SDL_ceilf((i / sprite.height) * sy) + (j % (u32)SDL_floorf(sy));
				put_pixel(x, y, sprite.bitmap[i]);
				put_pixel(x, y + 1, sprite.bitmap[i]); // look idk man i just work here
				
		}
	}
}

void spinning_tri(struct vec2 pos, f32 scale, f32 rotation) {
	struct vec2 origin = {1,1};
	struct vec2 tri_point1;
	tri_point1.x = ((origin.x * SDL_cos(rotation) * scale) - (origin.y * SDL_sin(rotation) * scale));
	tri_point1.y = ((origin.x * SDL_sin(rotation) * scale) + (origin.y * SDL_cos(rotation) * scale));

	tri_point1.x += pos.x / 2;
	tri_point1.y += pos.y / 2;

	struct vec2 tri_point2;
	tri_point2.x = ((origin.x * SDL_cos(rotation+90) * scale) - (origin.y * SDL_sin(rotation+90) * scale));
	tri_point2.y = ((origin.x * SDL_sin(rotation+90) * scale) + (origin.y * SDL_cos(rotation+90) * scale));

	tri_point2.x += pos.x / 2;
	tri_point2.y += pos.y / 2;

	struct vec2 tri_point3;
	tri_point3.x = ((origin.x * SDL_cos(rotation+180) * scale) - (origin.y * SDL_sin(rotation+180) * scale));
	tri_point3.y = ((origin.x * SDL_sin(rotation+180) * scale) + (origin.y * SDL_cos(rotation+180) * scale));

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

	sdl_init();

	f32 rotation = 0;
	f32 scale = 1;
	struct vec2 tri_pos = {-100, 200};

	/* Frame loop */
	while (is_running) {
		u64 start = SDL_GetPerformanceCounter();

		sdl_pollInput();

		/* Start drawing */
		clear(C_MAGENTA);

		spinning_tri(tri_pos, 40, rotation);

		draw_scaled_sprite(0, 0, scale, scale, 0, S_box);

		if (rotation == 361) {
			rotation = 0;
		} else {
			rotation += 0.01;
		}

		if (scale > 16) {
			scale = 1;
		} else {
			scale += 0.05;
		}

		tri_pos.y = (SDL_sin(rotation * 2) * 100) + W_HEIGHT;

		if (tri_pos.x >= W_WIDTH * 2.5) {
			tri_pos.x = -100;
		} else {
			tri_pos.x++;
		}

		sdl_update(framebuffer, start);
	}

	sdl_exit();

	return EXIT_SUCCESS;
}
