#include "beep.h"
#include "settings.h"

#ifdef PBL_SPEAKER

// Measured from the original's period.mp3 and dash.mp3: a pure sine.
#define BEEP_HZ 500
#define BEEP_DOT_MS 180
#define BEEP_DASH_MS 510

bool beep_enabled(void) { return g_settings.beep != LevelOff; }

void beep_stop(void) { speaker_stop(); }

void beep_mark(char mark) {
  if (!beep_enabled()) return;
  static const uint8_t s_volumes[NumLevels] = {0, 30, 60, 100};
  speaker_stop();
  speaker_play_tone(BEEP_HZ, mark == '.' ? BEEP_DOT_MS : BEEP_DASH_MS,
                    s_volumes[g_settings.beep], SpeakerWaveformSine);
}

#else

bool beep_enabled(void) { return false; }
void beep_stop(void) {}
void beep_mark(char mark) {}

#endif
