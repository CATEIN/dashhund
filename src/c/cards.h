#pragma once
#include <pebble.h>
#include "game.h"

// Full-screen messages: encouragement, the finale, and challenge results.
void cards_push_milestone(Milestone milestone);
void cards_push_result(int score, int best, bool is_best);
