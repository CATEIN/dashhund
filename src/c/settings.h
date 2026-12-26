#pragma once
#include <pebble.h>

typedef enum { LevelOff, LevelLow, LevelMedium, LevelHigh, NumLevels } Level;

typedef struct {
  uint8_t vibe;             // Level
  uint8_t timeout;          // index into the letter timeouts
  bool down_only;           // Down alone: tap for a dot, hold for a dash
  bool vibe_new_letters;    // buzz a letter's code the first time it is met
  uint8_t beep;             // Level; absent in saves from before beeps
} Settings;

extern Settings g_settings;

void settings_load(void);
uint32_t settings_timeout_ms(void);  // 0 = never, letters are sent with Select

void progress_reset(void);  // in main.c

// The page opened by holding Select: practice letters, and the settings page.
void menu_push(void);
