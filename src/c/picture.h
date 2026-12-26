#pragma once
#include <pebble.h>

// Draws the letter pictures, and the bare letters and numbers, with Pebble's stretch.
// There is one picture at a time, shared by whichever window is on top.

// Icon art is 80px on the black and white watch, 160px on the larger colour ones.
#define ICON_SIZE PBL_IF_COLOR_ELSE(160, 80)

typedef bool (*MarkLit)(int mark);
typedef void (*PictureDone)(void);

void picture_attach(Layer *layer);  // the layer to redraw as it moves
void picture_load(char symbol, const char *code);
void picture_unload(void);
const char *picture_name(char symbol);

void picture_enter(int duration_ms, PictureDone done);
void picture_leave(int duration_ms, PictureDone done);
void picture_cancel(void);  // stop moving; `done` is not called
bool picture_leaving(void);
int picture_stretch(int x);  // how far something at x is displaced just now

void picture_draw_hint(GContext *ctx, GPoint origin, MarkLit lit);
void picture_draw_symbol(GContext *ctx, GPoint origin);

void draw_stroke(GContext *ctx, GPoint a, GPoint b, int width, GColor colour);
void draw_disc(GContext *ctx, GPoint centre, int radius, GColor colour);
