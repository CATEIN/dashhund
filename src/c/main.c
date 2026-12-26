#include <pebble.h>
#include "beep.h"
#include "cards.h"
#include "game.h"
#include "picture.h"
#include "settings.h"
#include "vibe.h"

#define PERSIST_PROGRESS 1

#define BAR_WIDTH PBL_IF_ROUND_ELSE(40, PBL_IF_COLOR_ELSE(34, 30))
#define CENTRE_X PBL_IF_ROUND_ELSE(118, PBL_IF_COLOR_ELSE(83, 57))  // of the space beside the bar
#define ICON_X (CENTRE_X - ICON_SIZE / 2)
#define WORD_Y PBL_IF_ROUND_ELSE(12, PBL_IF_COLOR_ELSE(-3, 0))
#define ICON_Y PBL_IF_ROUND_ELSE(48, PBL_IF_COLOR_ELSE(28, 34))
#define NAME_Y PBL_IF_ROUND_ELSE(205, PBL_IF_COLOR_ELSE(184, 114))
#define INPUT_Y PBL_IF_ROUND_ELSE(241, PBL_IF_COLOR_ELSE(220, 155))
#define INPUT_MAX_WIDTH PBL_IF_ROUND_ELSE(116, PBL_IF_COLOR_ELSE(156, 108))
#define MARK_WIDTH PBL_IF_COLOR_ELSE(9, 7)

#define FRAME_MS 33
#define OUT_MS 260
#define IN_MS 440
#define CHALLENGE_IN_MS 220
#define CHALLENGE_SECONDS 60
#define DONE_HOLD_MS 600
#define GAP_MS 220
#define HOLD_FOR_DASH_MS 200  // in Down only mode
#define MISTAKES_BEFORE_REPLAY 4

static const int8_t SHAKE[] = {-6, 6, -4, 4, -2, 0};

static Window *s_window;
static Layer *s_layer;
static AppTimer *s_advance_timer, *s_play_timer, *s_shake_timer, *s_submit_timer, *s_hold_timer,
    *s_clock_timer;
static int s_play_mark = -1;  // mark being demonstrated, or -1
static bool s_play_on, s_play_vibe;
static int s_dx, s_shake_frame;
static int s_colour, s_seconds_left;

static GColor background(void) {
#ifdef PBL_COLOR
  const GColor colours[] = {GColorMintGreen, GColorCeleste, GColorPastelYellow, GColorMelon};
  return colours[s_colour];
#else
  return GColorWhite;
#endif
}

// ---------------------------------------------------------------- feedback

static void cancel_timer(AppTimer **timer) {
  if (*timer) app_timer_cancel(*timer);
  *timer = NULL;
}

static void stop_playback(void) {
  if (s_play_timer) {
    vibes_cancel();
    beep_stop();
  }
  cancel_timer(&s_play_timer);
  s_play_mark = -1;
  s_play_on = false;
}

// Demonstrates the letter: each mark lights up, beeps and (optionally) buzzes in turn.
static void play_step(void *context) {
  s_play_timer = NULL;
  const char *code = game_code();
  if (s_play_on) {
    s_play_on = false;
    s_play_timer = app_timer_register(GAP_MS, play_step, NULL);
  } else if (code[++s_play_mark]) {
    s_play_on = true;
    beep_mark(code[s_play_mark]);
    if (s_play_vibe) vibe_mark(code[s_play_mark]);
    s_play_timer = app_timer_register(code[s_play_mark] == '.' ? DOT_MS : DASH_MS, play_step, NULL);
  } else {
    s_play_mark = -1;
  }
  layer_mark_dirty(s_layer);
}

static void start_playback(uint32_t delay, bool vibe) {
  stop_playback();
  s_play_vibe = vibe;
  s_play_timer = app_timer_register(delay, play_step, NULL);
}

static void shake(void *context) {
  s_shake_timer = NULL;
  s_dx = SHAKE[s_shake_frame++];
  if (s_shake_frame < (int)ARRAY_LENGTH(SHAKE)) {
    s_shake_timer = app_timer_register(FRAME_MS, shake, NULL);
  }
  layer_mark_dirty(s_layer);
}

static void start_shake(void) {
  cancel_timer(&s_shake_timer);
  s_shake_frame = 0;
  shake(NULL);
}

// ---------------------------------------------------------------- drawing

static bool mark_lit(int i) {
  if (s_play_mark >= 0) return s_play_on && i == s_play_mark;
  return game_letter_done() || (game_typed_matches() && i < (int)strlen(game_typed()));
}

static void draw_word(GContext *ctx) {
  const GFont font = fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD);
  static uint8_t s_letter_widths[128];  // measuring text is slow
  const char *word = game_word();
  const int length = strlen(word), current = game_position();
  int widths[16], total = 0, before = 0;
  for (int i = 0; i < length; i++) {
    const char text[] = {word[i], '\0'};
    uint8_t *letter_width = &s_letter_widths[(int)word[i]];
    if (!*letter_width) {
      *letter_width = 5 + graphics_text_layout_get_content_size(
          text, font, GRect(0, 0, 60, 40), GTextOverflowModeWordWrap, GTextAlignmentLeft).w;
    }
    widths[i] = *letter_width;
    if (i < current) before += widths[i];
    total += widths[i];
  }
  // Long words scroll to keep the current letter in view.
  const int half = PBL_IF_ROUND_ELSE(66, CENTRE_X - 3);
  const int min = CENTRE_X - half, max = CENTRE_X + half;
  int x = CENTRE_X - total / 2;
  if (total > max - min) {
    x = CENTRE_X - before - widths[current] / 2;
    if (x > min) x = min;
    if (x < max - total) x = max - total;
  }
  for (int i = 0; i < length; i++) {
    const char text[] = {word[i], '\0'};
    const bool inside = x >= min - 2 && x + widths[i] <= max + 2;
    if (i == current) {
      graphics_context_set_fill_color(ctx, GColorBlack);
      graphics_fill_rect(ctx, GRect(x, WORD_Y + 5, widths[i], 26), 3, GCornersAll);
    }
    if (inside) {
      graphics_context_set_text_color(
          ctx, i == current ? GColorWhite
                            : i < current ? GColorBlack : PBL_IF_COLOR_ELSE(GColorDarkGray, GColorBlack));
      graphics_draw_text(ctx, text, font, GRect(x - 5, WORD_Y, widths[i] + 10, 34),
                         GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
    }
    x += widths[i];
  }
}

// What has been typed so far; with the picture showing, also the marks still to come.
static void draw_input(GContext *ctx) {
  const char *typed = game_typed();
  const int entered = strlen(typed);
  const bool guide = game_hint() == HintPicture && game_typed_matches();
  const char *code = guide ? game_code() : typed;
  const int count = strlen(code);
  int units = count ? count - 1 : 0;  // a dot and a gap are one mark wide, a dash is three
  for (int i = 0; i < count; i++) units += code[i] == '-' ? 3 : 1;
  int w = MARK_WIDTH;
  while (w > 3 && units * w > INPUT_MAX_WIDTH) w -= 2;  // long codes shrink to fit
  const int dash = 2 * w, gap = w, total = units * w;
  int x = CENTRE_X - total / 2 + w / 2;
  for (int i = 0; i < count; i++) {
    const int run = code[i] == '-' ? dash : 0;
    const GPoint a = GPoint(x, INPUT_Y), b = GPoint(x + run, INPUT_Y);
    for (int pass = 0; pass < ((s_play_mark >= 0 ? mark_lit(i) : i < entered) ? 1 : 2); pass++) {
      const int t = pass ? (w > 5 ? w - 4 : 1) : w;
      const GColor colour = pass ? background() : GColorBlack;
      if (run) draw_stroke(ctx, a, b, t, colour);
      else draw_disc(ctx, a, t / 2, colour);
    }
    x += run + w + gap;
  }
}

static void draw_dot(GContext *ctx, GPoint c) {
  draw_disc(ctx, c, PBL_IF_COLOR_ELSE(5, 4), GColorWhite);
}

static void draw_dash(GContext *ctx, GPoint c) {
  const int reach = PBL_IF_ROUND_ELSE(6, PBL_IF_COLOR_ELSE(7, 6));
  draw_stroke(ctx, GPoint(c.x - reach, c.y), GPoint(c.x + reach, c.y),
              PBL_IF_COLOR_ELSE(9, 7), GColorWhite);
}

static void draw_question(GContext *ctx, GPoint c) {
  static const GPoint s_hook[] = {{-5, -5}, {-5, -7}, {-3, -9}, {3, -9}, {5, -7},
                                  {5, -3}, {0, 2}, {0, 4}};
  for (int i = 1; i < (int)ARRAY_LENGTH(s_hook); i++) {
    draw_stroke(ctx, GPoint(c.x + s_hook[i - 1].x, c.y + s_hook[i - 1].y),
                GPoint(c.x + s_hook[i].x, c.y + s_hook[i].y), 3, GColorWhite);
  }
  draw_disc(ctx, GPoint(c.x, c.y + 10), 2, GColorWhite);
}

// An action bar naming the buttons: dot, hint (when there is one to give) and dash.
static void draw_bar(GContext *ctx, GRect bounds) {
  const int w = bounds.size.w, middle = bounds.size.h / 2;
#ifdef PBL_ROUND
  const int radius = 200, spread = 46;
  draw_disc(ctx, GPoint(w - BAR_WIDTH + radius, middle), radius, GColorBlack);
  const int x = w - BAR_WIDTH / 2, side_x = x - 1;
#else
  const int spread = bounds.size.h * 32 / 100;
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, GRect(w - BAR_WIDTH, 0, BAR_WIDTH, bounds.size.h), 0, GCornerNone);
  const int x = w - BAR_WIDTH / 2, side_x = x;
#endif
  const GPoint up = GPoint(side_x, middle - spread), down = GPoint(side_x, middle + spread);
  if (g_settings.down_only) {
    draw_disc(ctx, GPoint(down.x - 8, down.y), 3, GColorWhite);
    draw_stroke(ctx, GPoint(down.x + 1, down.y), GPoint(down.x + 7, down.y), 7, GColorWhite);
  } else {
    draw_dot(ctx, up);
    draw_dash(ctx, down);
  }
  if (game_mode() != ModeChallenge && game_hint() != HintPicture && !game_typed()[0]) draw_question(ctx, GPoint(x, middle));
}

static void draw_game(Layer *layer, GContext *ctx) {
  const GRect bounds = layer_get_bounds(layer);
  graphics_context_set_fill_color(ctx, background());
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);

  const Hint hint = game_hint();
  const GPoint origin = GPoint(ICON_X + s_dx, ICON_Y);
  if (hint == HintPicture) picture_draw_hint(ctx, origin, mark_lit);
  else picture_draw_symbol(ctx, origin);

  char text[16] = "";
  int x = CENTRE_X;
  if (game_mode() == ModeChallenge) {
    if (s_clock_timer) {
      snprintf(text, sizeof(text), "%ds  |  %d", s_seconds_left, game_challenge_score());
    } else {
      snprintf(text, sizeof(text), "%ds: go!", s_seconds_left);
    }
  } else if (hint != HintNone) {
    snprintf(text, sizeof(text), "%s", picture_name(game_letter()));
    x += s_dx + picture_stretch(ICON_SIZE / 2);
  }
  graphics_context_set_text_color(ctx, GColorBlack);
  graphics_draw_text(ctx, text, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD),
                     GRect(x - 80, NAME_Y, 160, 28), GTextOverflowModeWordWrap,
                     GTextAlignmentCenter, NULL);
  draw_word(ctx);
  draw_input(ctx);
  draw_bar(ctx, bounds);
}

// ---------------------------------------------------------------- game flow

static uint32_t random_number(void) { return rand(); }

static void save(void) {
  persist_write_data(PERSIST_PROGRESS, game_progress(), sizeof(Progress));
}

void progress_reset(void) {
  game_init(NULL, random_number);
  save();
}

static void show_letter(void) {
  picture_load(game_letter(), game_code());
  picture_enter(game_mode() == ModeChallenge ? CHALLENGE_IN_MS : IN_MS, NULL);
  if (game_hint() != HintPicture) return;
  // The original beeps an unlearned letter every time; it is only buzzed on first meeting.
  const bool vibe = game_introduce() && g_settings.vibe_new_letters;
  if (vibe || beep_enabled()) start_playback(600, vibe);
}

static void next_letter(void) {
  if (game_advance()) s_colour = (s_colour + 1) % 4;
}

static void leave_done(void) {
  next_letter();
  show_letter();
}

static void leave(void *context) {
  s_advance_timer = NULL;
  const Milestone milestone = game_take_milestone();
  if (milestone) {
    next_letter();
    save();
    cards_push_milestone(milestone);
  } else {
    picture_leave(OUT_MS, leave_done);
  }
}

// Is a finished letter still on screen, or on its way out? If so, clear it away.
static bool cancel_leaving(void) {
  if (!s_advance_timer && !picture_leaving()) return false;
  cancel_timer(&s_advance_timer);
  picture_cancel();
  return true;
}

static void tick(void *context) {
  s_clock_timer = NULL;
  if (--s_seconds_left > 0) {
    s_clock_timer = app_timer_register(1000, tick, NULL);
    layer_mark_dirty(s_layer);
    return;
  }
  const bool best = game_finish_challenge();
  save();
  cards_push_result(game_challenge_score(), game_progress()->best, best);
}

// Judges the letter, as the original does when the morse keyboard commits it.
static void submit(void *context) {
  s_submit_timer = NULL;
  const Hint before = game_hint();
  if (game_submit()) {
    if (game_mode() == ModeChallenge) {  // no pauses against the clock
      leave_done();
      return;
    }
    s_advance_timer = app_timer_register(DONE_HOLD_MS, leave, NULL);
    save();  // now, while nothing is moving, as writing to flash is slow
  } else {
    vibe_mistake();
    start_shake();
    if (before != HintPicture && game_hint() == HintPicture) picture_enter(IN_MS, NULL);
    if (game_mistakes() == MISTAKES_BEFORE_REPLAY) start_playback(1000, true);
  }
  layer_mark_dirty(s_layer);
}

// Any key press: hold off judging the letter, and end whatever was in progress.
static void begin_key(void) {
  cancel_timer(&s_submit_timer);
  if (cancel_leaving()) leave_done();  // fast typists need not wait for the transition
  stop_playback();
}

static void type(char mark) {
  game_type(mark);
  vibe_mark(mark);
  beep_mark(mark);
  if (game_mode() == ModeChallenge) {  // judged at once, as waiting would eat the clock
    if (!s_clock_timer) s_clock_timer = app_timer_register(1000, tick, NULL);
    if (!game_typed_matches() || !strcmp(game_typed(), game_code())) submit(NULL);
    layer_mark_dirty(s_layer);
    return;
  }
  const uint32_t timeout = settings_timeout_ms();
  if (timeout) s_submit_timer = app_timer_register(timeout, submit, NULL);
  layer_mark_dirty(s_layer);
}

static void up_pressed(ClickRecognizerRef recognizer, void *context) {
  if (g_settings.down_only) return;
  begin_key();
  type('.');
}

static void held(void *context) {
  s_hold_timer = NULL;
  type('-');
}

static void down_pressed(ClickRecognizerRef recognizer, void *context) {
  begin_key();
  if (g_settings.down_only) s_hold_timer = app_timer_register(HOLD_FOR_DASH_MS, held, NULL);
  else type('-');
}

static void down_released(ClickRecognizerRef recognizer, void *context) {
  if (!s_hold_timer) return;  // already a dash
  cancel_timer(&s_hold_timer);
  type('.');
}

// Sends the letter without waiting; with nothing typed, shows the hint.
static void select_click(ClickRecognizerRef recognizer, void *context) {
  if (game_letter_done() || game_mode() == ModeChallenge) return;
  if (game_typed()[0]) {
    cancel_timer(&s_submit_timer);
    submit(NULL);
    return;
  }
  const bool revealed = game_hint() != HintPicture;
  game_peek();
  if (revealed) picture_enter(IN_MS, NULL);
  start_playback(revealed ? IN_MS : 150, true);
  layer_mark_dirty(s_layer);
}

static void select_long_click(ClickRecognizerRef recognizer, void *context) { menu_push(); }

static void click_config(void *context) {
  window_raw_click_subscribe(BUTTON_ID_UP, up_pressed, NULL, NULL);
  window_raw_click_subscribe(BUTTON_ID_DOWN, down_pressed, down_released, NULL);
  window_single_click_subscribe(BUTTON_ID_SELECT, select_click);
  window_long_click_subscribe(BUTTON_ID_SELECT, 500, select_long_click, NULL);
}

// ---------------------------------------------------------------- lifecycle

// The menu may have changed the lesson, so start the current letter afresh.
static void appear(Window *window) {
  picture_attach(s_layer);
  game_clear_typed();
  if (game_mode() == ModeChallenge) game_start_challenge();  // a fresh round each time
  s_seconds_left = CHALLENGE_SECONDS;
  show_letter();
}

static void disappear(Window *window) {
  stop_playback();
  cancel_timer(&s_submit_timer);
  cancel_timer(&s_hold_timer);
  cancel_timer(&s_clock_timer);
  if (cancel_leaving()) next_letter();
  picture_cancel();
  cancel_timer(&s_shake_timer);
  s_dx = 0;
  save();
}

static void init(void) {
  srand(time(NULL));
  settings_load();
  Progress saved = {};  // older saves are shorter
  const bool loaded =
      persist_read_data(PERSIST_PROGRESS, &saved, sizeof(saved)) >= (int)offsetof(Progress, seen);
  game_init(loaded ? &saved : NULL, random_number);

  s_window = window_create();
  Layer *root = window_get_root_layer(s_window);
  s_layer = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_layer, draw_game);
  layer_add_child(root, s_layer);
  window_set_click_config_provider(s_window, click_config);
  window_set_window_handlers(s_window, (WindowHandlers){.appear = appear, .disappear = disappear});
  window_stack_push(s_window, true);
}

static void deinit(void) {
  picture_unload();
  layer_destroy(s_layer);
  window_destroy(s_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
