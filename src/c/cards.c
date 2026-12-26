#include "cards.h"
#include "picture.h"
#include "vibe.h"

#define VISUAL_SIZE PBL_IF_COLOR_ELSE(100, 64)
#define VISUAL_Y PBL_IF_ROUND_ELSE(22, PBL_IF_COLOR_ELSE(12, 6))
#define TITLE_Y (VISUAL_Y + VISUAL_SIZE + PBL_IF_COLOR_ELSE(2, 0))
#define TEXT_Y (TITLE_Y + 32)
#define REVEAL_MS 700
#define IGNORE_KEYS_MS 700  // so that keying on does not dismiss a card unread

typedef enum { VisualPie, VisualStar, VisualNumber } Visual;
typedef void (*CardAnswer)(ButtonId button);

static Window *s_card, *s_finale;
static Layer *s_card_layer, *s_finale_layer;
static Visual s_visual;
static int s_value, s_reveal;  // s_reveal runs from 0 to 1000
static char s_title[20], s_text[48];
static CardAnswer s_answer;
static Animation *s_animation;
static AppTimer *s_ignore_timer;

// ---------------------------------------------------------------- cards

static void draw_pie(GContext *ctx, GPoint centre) {  // s_value quarters, the last sweeping in
  const int r = VISUAL_SIZE / 2 - 2, edge = PBL_IF_COLOR_ELSE(7, 4), gap = edge + PBL_IF_COLOR_ELSE(5, 3);
  draw_disc(ctx, centre, r, GColorBlack);
  draw_disc(ctx, centre, r - edge, GColorWhite);
  const int32_t angle = TRIG_MAX_ANGLE / 4 * (s_value - 1) + TRIG_MAX_ANGLE / 4 * s_reveal / 1000;
  const int inner = r - gap;
  graphics_context_set_fill_color(ctx, PBL_IF_COLOR_ELSE(GColorOrange, GColorBlack));
  graphics_fill_radial(ctx, GRect(centre.x - inner, centre.y - inner, 2 * inner + 1, 2 * inner + 1),
                       GOvalScaleModeFitCircle, inner, 0, angle);
}

static void draw_star(GContext *ctx, GPoint centre) {  // the wand's star, grown to full size
  static const int8_t s_points[][2] = {{0, -18}, {6, 0}, {16, 0}, {8, 8}, {12, 20},
                                       {0, 14}, {-12, 20}, {-8, 8}, {-16, 0}, {-6, 0}};
  const int full = VISUAL_SIZE * 1000 / 42;
  const int scale = s_reveal < 700 ? full * s_reveal * 115 / 70000     // a little too big,
                                   : full * (1150 - (s_reveal - 700) / 2) / 1000;
  GPoint points[ARRAY_LENGTH(s_points)];
  for (int i = 0; i < (int)ARRAY_LENGTH(points); i++) {
    points[i] = GPoint(centre.x + s_points[i][0] * scale / 1000,
                       centre.y + s_points[i][1] * scale / 1000);
  }
  GPath path = {.num_points = ARRAY_LENGTH(points), .points = points};
  graphics_context_set_fill_color(ctx, PBL_IF_COLOR_ELSE(GColorOrange, GColorWhite));
  gpath_draw_filled(ctx, &path);
  graphics_context_set_stroke_color(ctx, GColorBlack);
  graphics_context_set_stroke_width(ctx, PBL_IF_COLOR_ELSE(7, 4));
  gpath_draw_outline(ctx, &path);
}

static void draw_number(GContext *ctx, GPoint centre) {  // counts up
  char text[8];
  snprintf(text, sizeof(text), "%d", s_value * s_reveal / 1000);
  graphics_draw_text(ctx, text, fonts_get_system_font(FONT_KEY_BITHAM_42_BOLD),
                     GRect(centre.x - 60, centre.y - 26, 120, 48), GTextOverflowModeWordWrap,
                     GTextAlignmentCenter, NULL);
}

static void draw_card(Layer *layer, GContext *ctx) {
  const int width = layer_get_bounds(layer).size.w;
  const GPoint centre = GPoint(width / 2, VISUAL_Y + VISUAL_SIZE / 2);
  graphics_context_set_text_color(ctx, GColorBlack);
  if (s_visual == VisualPie) draw_pie(ctx, centre);
  else if (s_visual == VisualStar) draw_star(ctx, centre);
  else draw_number(ctx, centre);
  graphics_draw_text(ctx, s_title, fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD),
                     GRect(0, TITLE_Y, width, 34), GTextOverflowModeWordWrap,
                     GTextAlignmentCenter, NULL);
  graphics_draw_text(ctx, s_text,
                     fonts_get_system_font(PBL_IF_COLOR_ELSE(FONT_KEY_GOTHIC_24_BOLD, FONT_KEY_GOTHIC_18_BOLD)),
                     GRect(4, TEXT_Y, width - 8, 82), GTextOverflowModeWordWrap,
                     GTextAlignmentCenter, NULL);
}

static void reveal(Animation *animation, const AnimationProgress progress) {
  s_reveal = progress * 1000 / ANIMATION_NORMALIZED_MAX;
  layer_mark_dirty(s_card_layer);
}

static void reveal_stopped(Animation *animation, bool finished, void *context) { s_animation = NULL; }

static void stop_ignoring(void *context) { s_ignore_timer = NULL; }

static void card_click(ClickRecognizerRef recognizer, void *context) {
  if (s_ignore_timer) return;
  if (s_answer) s_answer(click_recognizer_get_button_id(recognizer));
  window_stack_remove(s_card, true);
}

static void card_clicks(void *context) {
  for (ButtonId button = BUTTON_ID_BACK; button < NUM_BUTTONS; button++) {
    window_single_click_subscribe(button, card_click);
  }
}

static void card_unload(Window *window) {
  if (s_animation) animation_unschedule(s_animation);
  if (s_ignore_timer) app_timer_cancel(s_ignore_timer);
  s_ignore_timer = NULL;
  layer_destroy(s_card_layer);
  window_destroy(window);
  s_card = NULL;
}

static void push_card(Visual visual, int value, const char *title, const char *text, CardAnswer answer) {
  static const AnimationImplementation s_implementation = {.update = reveal};
  s_visual = visual;
  s_value = value;
  s_answer = answer;
  s_reveal = 0;
  snprintf(s_title, sizeof(s_title), "%s", title);
  snprintf(s_text, sizeof(s_text), "%s", text);
  s_card = window_create();
  window_set_background_color(s_card, PBL_IF_COLOR_ELSE(GColorPastelYellow, GColorWhite));
  Layer *root = window_get_root_layer(s_card);
  s_card_layer = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_card_layer, draw_card);
  layer_add_child(root, s_card_layer);
  window_set_click_config_provider(s_card, card_clicks);
  window_set_window_handlers(s_card, (WindowHandlers){.unload = card_unload});
  window_stack_push(s_card, true);

  s_animation = animation_create();
  animation_set_implementation(s_animation, &s_implementation);
  animation_set_delay(s_animation, 300);
  animation_set_duration(s_animation, REVEAL_MS);
  animation_set_handlers(s_animation, (AnimationHandlers){.stopped = reveal_stopped}, NULL);
  animation_schedule(s_animation);
  s_ignore_timer = app_timer_register(IGNORE_KEYS_MS, stop_ignoring, NULL);
  vibe_cheer();
}

// ---------------------------------------------------------------- finale

#define FINALE_IN_MS 300
#define FINALE_OUT_MS 200

static int s_parade;  // 0 = A

static bool all_lit(int mark) { return true; }

static void finale_answer(ButtonId button) {
  if (button == BUTTON_ID_UP) game_start_challenge();
  else if (button == BUTTON_ID_DOWN) game_start_numbers();
}

static void end_parade(void) {
  Window *finale = s_finale;
  push_card(VisualStar, 0, "You did it!", "All 26 letters!\nUp: challenge\nDown: numbers", finale_answer);
  window_stack_remove(finale, false);
}

static void parade_next(void);

static void parade_leave(void) { picture_leave(FINALE_OUT_MS, parade_next); }

static void parade_show(void) {
  picture_load('A' + s_parade, game_code_for('A' + s_parade));
  picture_enter(FINALE_IN_MS, parade_leave);
}

static void parade_next(void) {
  if (++s_parade < NUM_LETTERS) parade_show();
  else end_parade();
}

static void draw_finale(Layer *layer, GContext *ctx) {
  const GRect bounds = layer_get_bounds(layer);
#ifdef PBL_COLOR
  const GColor colours[] = {GColorMintGreen, GColorCeleste, GColorPastelYellow, GColorMelon};
  graphics_context_set_fill_color(ctx, colours[s_parade / 7]);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);
#endif
  if (s_parade >= NUM_LETTERS) return;
  const int x = (bounds.size.w - ICON_SIZE) / 2, y = (bounds.size.h - ICON_SIZE - 30) / 2;
  picture_draw_hint(ctx, GPoint(x, y), all_lit);
  graphics_context_set_text_color(ctx, GColorBlack);
  graphics_draw_text(ctx, picture_name('A' + s_parade), fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD),
                     GRect(picture_stretch(ICON_SIZE / 2), y + ICON_SIZE, bounds.size.w, 34),
                     GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
}

static void skip_click(ClickRecognizerRef recognizer, void *context) { end_parade(); }

static void finale_clicks(void *context) {
  window_single_click_subscribe(BUTTON_ID_BACK, skip_click);
  window_single_click_subscribe(BUTTON_ID_SELECT, skip_click);  // Up and Down may be stray keying
}

static void finale_appear(Window *window) {
  picture_attach(s_finale_layer);
  s_parade = 0;
  parade_show();
}

static void finale_disappear(Window *window) { picture_cancel(); }

static void finale_unload(Window *window) {
  layer_destroy(s_finale_layer);
  window_destroy(window);
  s_finale = NULL;
}

static void push_finale(void) {
  s_finale = window_create();
  Layer *root = window_get_root_layer(s_finale);
  s_finale_layer = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_finale_layer, draw_finale);
  layer_add_child(root, s_finale_layer);
  window_set_click_config_provider(s_finale, finale_clicks);
  window_set_window_handlers(s_finale, (WindowHandlers){
    .appear = finale_appear, .disappear = finale_disappear, .unload = finale_unload,
  });
  window_stack_push(s_finale, true);
  vibe_cheer();
}

// ---------------------------------------------------------------- entry points

void cards_push_milestone(Milestone milestone) {
  switch (milestone) {
    case MilestoneNone:
      break;
    case MilestoneQuarter:
      push_card(VisualPie, 1, "Great start!", "A quarter of the\nletters learned", NULL);
      break;
    case MilestoneHalf:
      push_card(VisualPie, 2, "Halfway!", "Half the letters\nare yours", NULL);
      break;
    case MilestoneThreeQuarters:
      push_card(VisualPie, 3, "Nearly there!", "Three quarters\nof the way", NULL);
      break;
    case MilestoneLetters:
      push_finale();
      break;
    case MilestoneNumbers:
      push_card(VisualStar, 0, "Number one!", "All 10 numbers\nlearned", NULL);
      break;
  }
}

static void result_answer(ButtonId button) {
  if (button == BUTTON_ID_BACK) game_start_lesson();  // otherwise another round
}

void cards_push_result(int score, int best, bool is_best) {
  char text[48];
  // The usual measure: five letters to a word, and a round lasts a minute.
  snprintf(text, sizeof(text), "%d.%d words a min\nBest: %d\nSelect: again", score / 5, score % 5 * 2, best);
  push_card(VisualNumber, score, is_best ? "New best!" : "Time's up!", text, result_answer);
}
