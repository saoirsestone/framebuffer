#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>

typedef int8_t    i8;
typedef int16_t   i16;
typedef int32_t   i32;
typedef int64_t   i64;

typedef uint8_t   u8;
typedef uint16_t  u16;
typedef uint32_t  u32;
typedef uint64_t  u64;

typedef float     f32;
typedef double    f64;

typedef int       b32;

typedef size_t    usize;
typedef ptrdiff_t isize;

#define W_TITLE "test"
#define W_SCALE 4
#define W_FRAMERATE (1.0f / 60.0f)
#define W_WIDTH 320
#define W_HEIGHT 240

// ARGB 8888 format
#define C_TRANS 0x00000000 // transparent

#define C_BLACK 0xFF000000
#define C_WHITE 0xFFFFFFFF

#define C_RED	0xFFFF0000
#define C_GREEN 0xFF00FF00
#define C_BLUE  0xFF0000FF

#define C_YELLOW	0xFFFFFF00
#define C_MAGENTA	0xFFFF00FF
#define C_CYAN		0xFF00FFFF

struct sprite {
	u16 width;
	u16 height;
	u32 *bitmap;
};

struct vec2 {
	float x;
	float y;
};

static u8 is_running = 1;