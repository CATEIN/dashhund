#pragma once
#include <pebble.h>

// Does nothing on watches without a speaker (Round 2).
void beep_mark(char mark);
void beep_stop(void);
bool beep_enabled(void);
