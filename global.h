#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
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

#define W_WIDTH 320
#define W_HEIGHT 200

#define C_BLACK 0x00000000
#define C_WHITE 0x00FFFFFF
#define C_RED	0x00FF0000

struct sprite {
	u16 width;
	u16 height;
	u32 *bitmap;
};

struct vec2 {
	float x;
	float y;
};

struct mat2 {
	float a, b;		// matrix with [ a, b ]
	float c, d;		//			   [ c, d ]
};