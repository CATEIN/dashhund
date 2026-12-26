#include "settings.h"
#include "beep.h"
#include "game.h"
#include "letters.h"
#include "vibe.h"

#define PERSIST_SETTINGS 2

enum {
  RowVibe,
#ifdef PBL_SPEAKER
  RowBeep,
#endif
  RowTimeout, RowDownOnly, RowNewLetters, RowReset, NumSettings
};
enum { RowLetters, RowPractice, RowNumbers, RowChallenge, RowSettings, NumMenuRows };

static const uint16_t TIMEOUTS[] = {500, 1000, 1500, 2000, 0};
static const char *const TIMEOUT_NAMES[] = {"0.5 seconds", "1 second", "1.5 seconds", "2 seconds",
                                            "Never: Select sends"};
static const char *const LEVEL_NAMES[] = {"Off", "Low", "Medium", "High"};

Settings g_settings = {
  .vibe = LevelHigh, .timeout = 1, .down_only = false, .vibe_new_letters = true, .beep = LevelMedium,
};

static bool s_confirm_reset, s_was_reset;

void settings_load(void) {
  Settings saved = g_settings;  // anything missing from an older save keeps its default
  if (persist_read_data(PERSIST_SETTINGS, &saved, sizeof(saved)) >= (int)offsetof(Settings, beep) &&
      saved.vibe < NumLevels && saved.beep < NumLevels && saved.timeout < ARRAY_LENGTH(TIMEOUTS)) {
    g_settings = saved;
  }
}

uint32_t settings_timeout_ms(void) { return TIMEOUTS[g_settings.timeout]; }

// ---------------------------------------------------------------- settings page

static uint16_t settings_rows(MenuLayer *menu, uint16_t section, void *context) { return NumSettings; }

static void draw_setting(GContext *ctx, const Layer *cell, MenuIndex *index, void *context) {
  const char *title = "", *value = "";
  switch (index->row) {
    case RowVibe:
      title = "Vibration";
      value = LEVEL_NAMES[g_settings.vibe];
      break;
#ifdef PBL_SPEAKER
    case RowBeep:
      title = "Beeps";
      value = beep_enabled() && speaker_is_muted() ? "Muted by the watch" : LEVEL_NAMES[g_settings.beep];
      break;
#endif
    case RowTimeout:
      title = "Letter timeout";
      value = TIMEOUT_NAMES[g_settings.timeout];
      break;
    case RowDownOnly:
      title = "Down only";
      value = g_settings.down_only ? "On: tap dot, hold dash" : "Off";
      break;
    case RowNewLetters:
      title = "Vibe new letters";
      value = g_settings.vibe_new_letters ? "Once" : "Off";
      break;
    case RowReset:
      title = "Reset progress";
      value = s_confirm_reset ? "Select again to erase" : s_was_reset ? "Done" : "Start over";
      break;
  }
  menu_cell_basic_draw(ctx, cell, title, value, NULL);
}

static void select_setting(MenuLayer *menu, MenuIndex *index, void *context) {
  switch (index->row) {
    case RowVibe:
      g_settings.vibe = (g_settings.vibe + 1) % NumLevels;
      vibe_mark('-');
      break;
#ifdef PBL_SPEAKER
    case RowBeep:
      g_settings.beep = (g_settings.beep + 1) % NumLevels;
      beep_stop();
      beep_mark('-');
      break;
#endif
    case RowTimeout:
      g_settings.timeout = (g_settings.timeout + 1) % ARRAY_LENGTH(TIMEOUTS);
      break;
    case RowDownOnly:
      g_settings.down_only = !g_settings.down_only;
      break;
    case RowNewLetters:
      g_settings.vibe_new_letters = !g_settings.vibe_new_letters;
      break;
    case RowReset:
      if (s_confirm_reset) {
        progress_reset();
        s_was_reset = true;
      }
      s_confirm_reset = !s_confirm_reset;
      break;
  }
  persist_write_data(PERSIST_SETTINGS, &g_settings, sizeof(g_settings));
  layer_mark_dirty(menu_layer_get_layer(menu));  // reloading would cancel the reset prompt
}

static void setting_changed(MenuLayer *menu, MenuIndex now, MenuIndex before, void *context) {
  s_confirm_reset = false;
  s_was_reset = false;
}

// ---------------------------------------------------------------- menu

static uint16_t menu_rows(MenuLayer *menu, uint16_t section, void *context) { return NumMenuRows; }

static void draw_menu_row(GContext *ctx, const Layer *cell, MenuIndex *index, void *context) {
  static const char *const s_locked = "Learn A to Z first";
  char status[24] = "";
  const char *title = "Settings";
  switch (index->row) {
    case RowLetters:
      title = "Letters";
      snprintf(status, sizeof(status), "%d of 26 learned", game_num_learned());
      break;
    case RowPractice:
      title = "Practice letters";
      if (game_practice()) {
        snprintf(status, sizeof(status), "Practicing %d", __builtin_popcount(game_practice()));
      } else {
        snprintf(status, sizeof(status), "Pick your own");
      }
      break;
    case RowNumbers:
      title = "Numbers";
      if (game_unlocked()) {
        snprintf(status, sizeof(status), "%d of 10 learned", game_num_numbers_learned());
      } else {
        snprintf(status, sizeof(status), "%s", s_locked);
      }
      break;
    case RowChallenge:
      title = "Challenge";
      if (!game_unlocked()) {
        snprintf(status, sizeof(status), "%s", s_locked);
      } else if (game_progress()->best) {
        snprintf(status, sizeof(status), "Best: %d", game_progress()->best);
      } else {
        snprintf(status, sizeof(status), "60 seconds, no hints");
      }
      break;
  }
  menu_cell_basic_draw(ctx, cell, title, status[0] ? status : NULL, NULL);
}

static void push_list(MenuLayerCallbacks callbacks);

static void select_menu_row(MenuLayer *menu, MenuIndex *index, void *context) {
  if (index->row == RowPractice) {
    letters_push();
  } else if (index->row != RowSettings) {
    if (index->row != RowLetters && !game_unlocked()) {
      vibe_mistake();
      return;
    }
    if (index->row == RowLetters) game_start_lesson();
    else if (index->row == RowNumbers) game_start_numbers();
    else game_start_challenge();
    window_stack_pop(true);
  } else {
    s_confirm_reset = s_was_reset = false;
    push_list((MenuLayerCallbacks){
      .get_num_rows = settings_rows,
      .draw_row = draw_setting,
      .select_click = select_setting,
      .selection_changed = setting_changed,
    });
  }
}

// A window holding one menu; it frees itself when closed.
static void unload_list(Window *window) {
  menu_layer_destroy(window_get_user_data(window));
  window_destroy(window);
}

static void push_list(MenuLayerCallbacks callbacks) {
  Window *window = window_create();
  Layer *root = window_get_root_layer(window);
  MenuLayer *menu = menu_layer_create(layer_get_bounds(root));
  menu_layer_set_callbacks(menu, NULL, callbacks);
  menu_layer_set_highlight_colors(menu, PBL_IF_COLOR_ELSE(GColorDukeBlue, GColorBlack), GColorWhite);
  menu_layer_set_click_config_onto_window(menu, window);
  layer_add_child(root, menu_layer_get_layer(menu));
  window_set_user_data(window, menu);
  window_set_window_handlers(window, (WindowHandlers){.unload = unload_list});
  window_stack_push(window, true);
}

void menu_push(void) {
  push_list((MenuLayerCallbacks){
    .get_num_rows = menu_rows,
    .draw_row = draw_menu_row,
    .select_click = select_menu_row,
  });
}
