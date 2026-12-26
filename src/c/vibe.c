#include "vibe.h"
#include "settings.h"

// The SDK has no strength control, so weaker levels pulse the motor quickly,
// which never lets it reach full power.
#define CYCLE_MS 20

static uint32_t s_segments[64];

static void play(const uint32_t *pattern, int count) {
  const uint32_t on_ms = (const uint8_t[]){0, 8, 13, CYCLE_MS}[g_settings.vibe];
  vibes_cancel();
  if (!on_ms) return;
  int n = 0;
  for (int i = 0; i < count; i++) {
    if (i % 2) {  // a pause, added to the off time that ended the last pulse
      if (n % 2) s_segments[n++] = pattern[i];
      else s_segments[n - 1] += pattern[i];
    } else if (on_ms == CYCLE_MS) {
      s_segments[n++] = pattern[i];
    } else {
      for (uint32_t t = 0; t < pattern[i] && n + 2 <= (int)ARRAY_LENGTH(s_segments); t += CYCLE_MS) {
        s_segments[n++] = on_ms;
        s_segments[n++] = CYCLE_MS - on_ms;
      }
    }
  }
  vibes_enqueue_custom_pattern((VibePattern){.durations = s_segments, .num_segments = n});
}

void vibe_mark(char mark) {
  const uint32_t duration = mark == '.' ? DOT_MS : DASH_MS;
  play(&duration, 1);
}

void vibe_mistake(void) {
  static const uint32_t s_pattern[] = {40, 60, 40, 60, 40};
  play(s_pattern, ARRAY_LENGTH(s_pattern));
}

void vibe_cheer(void) {
  static const uint32_t s_pattern[] = {60, 80, 60, 80, 200};
  play(s_pattern, ARRAY_LENGTH(s_pattern));
}
