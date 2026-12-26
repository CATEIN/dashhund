#include "letters.h"
#include <pebble.h>
#include "game.h"

#define COLUMNS 6
#define CELL_W PBL_IF_COLOR_ELSE(30, 23)
#define CELL_H PBL_IF_COLOR_ELSE(30, 22)
#define TITLE_Y PBL_IF_ROUND_ELSE(28, PBL_IF_COLOR_ELSE(8, 1))
#define GRID_Y PBL_IF_ROUND_ELSE(56, PBL_IF_COLOR_ELSE(38, 27))
#define FOOTER_Y PBL_IF_ROUND_ELSE(208, PBL_IF_COLOR_ELSE(194, 142))

static Layer *s_layer;
static uint32_t s_chosen;
static int s_cursor;

static void draw(Layer *layer, GContext *ctx) {
  const int width = layer_get_bounds(layer).size.w;
  const GFont font = fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD);
  graphics_context_set_text_color(ctx, GColorBlack);
  char title[24];
  if (s_chosen) {
    snprintf(title, sizeof(title), "Practice %d", __builtin_popcount(s_chosen));
  } else {
    snprintf(title, sizeof(title), "%d of 26 learned", game_num_learned());
  }
  graphics_draw_text(ctx, title, font, GRect(0, TITLE_Y, width, 22), GTextOverflowModeWordWrap,
                     GTextAlignmentCenter, NULL);
  graphics_draw_text(ctx, s_chosen ? "Back to start" : "Select to pick",
                     font, GRect(0, FOOTER_Y, width, 22),
                     GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);

  const int left = (width - COLUMNS * CELL_W) / 2;
  for (int i = 0; i < NUM_LETTERS; i++) {
    const int column = i % COLUMNS + (i >= 24 ? 2 : 0);  // centre the last two
    const GRect box = GRect(left + column * CELL_W + 1, GRID_Y + i / COLUMNS * CELL_H + 1,
                            CELL_W - 2, CELL_H - 2);
    const bool chosen = s_chosen & (1u << i);
    if (chosen) {
      graphics_context_set_fill_color(ctx, GColorBlack);
      graphics_fill_rect(ctx, box, 4, GCornersAll);
    }
    if (i == s_cursor) {
      graphics_context_set_stroke_color(ctx, PBL_IF_COLOR_ELSE(GColorOrange, GColorBlack));
      graphics_context_set_stroke_width(ctx, PBL_IF_COLOR_ELSE(3, 1));
      graphics_draw_round_rect(ctx, box, 4);
#ifdef PBL_BW
      graphics_context_set_stroke_color(ctx, chosen ? GColorWhite : GColorBlack);
      graphics_draw_round_rect(ctx, grect_inset(box, GEdgeInsets(1)), 3);
#endif
    }
    const char text[] = {'A' + i, '\0'};
    graphics_context_set_text_color(ctx, chosen ? GColorWhite : GColorBlack);
    graphics_draw_text(ctx, text, font,
                       GRect(box.origin.x, box.origin.y + box.size.h / 2 - 14, box.size.w, 22),
                       GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
    // Like the original's progress lights: a bar that grows with the letter's score.
    const int score = game_progress()->score[i];
    if (score > 0) {
      graphics_context_set_fill_color(ctx, chosen ? GColorWhite : GColorBlack);
      const int full = 12;
      graphics_fill_rect(ctx, GRect(box.origin.x + (box.size.w - full) / 2,
                                    box.origin.y + box.size.h - 4, full * score / SCORE_LIMIT, 2),
                         0, GCornerNone);
    }
  }
}

static void move(int step) {
  s_cursor = (s_cursor + step + NUM_LETTERS) % NUM_LETTERS;
  layer_mark_dirty(s_layer);
}

static void up_click(ClickRecognizerRef recognizer, void *context) { move(-1); }
static void down_click(ClickRecognizerRef recognizer, void *context) { move(1); }

static void select_click(ClickRecognizerRef recognizer, void *context) {
  s_chosen ^= 1u << s_cursor;
  layer_mark_dirty(s_layer);
}

// Leaving with letters chosen goes straight to practising them.
static void back_click(ClickRecognizerRef recognizer, void *context) {
  const bool changed = s_chosen != game_practice();
  game_set_practice(s_chosen);
  if (changed) window_stack_remove(window_get_user_data(context), false);
  window_stack_pop(true);
}

static void click_config(void *context) {
  window_single_repeating_click_subscribe(BUTTON_ID_UP, 120, up_click);
  window_single_repeating_click_subscribe(BUTTON_ID_DOWN, 120, down_click);
  window_single_click_subscribe(BUTTON_ID_SELECT, select_click);
  window_single_click_subscribe(BUTTON_ID_BACK, back_click);
}

static void unload(Window *window) {
  layer_destroy(s_layer);
  window_destroy(window);
}

void letters_push(void) {
  s_chosen = game_practice();
  s_cursor = 0;
  Window *window = window_create();
  window_set_background_color(window, PBL_IF_COLOR_ELSE(GColorMintGreen, GColorWhite));
  window_set_user_data(window, window_stack_get_top_window());  // the menu to close with us
  Layer *root = window_get_root_layer(window);
  s_layer = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_layer, draw);
  layer_add_child(root, s_layer);
  window_set_click_config_provider_with_context(window, click_config, window);
  window_set_window_handlers(window, (WindowHandlers){.unload = unload});
  window_stack_push(window, true);
}
