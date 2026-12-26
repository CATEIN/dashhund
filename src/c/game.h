#pragma once
#include <stdbool.h>
#include <stdint.h>

// Lesson logic, ported from Google's Morse Learn. No Pebble dependencies, so it
// can be unit tested on a computer (see test/test_game.c).

#define NUM_LETTERS 26
#define NUM_NUMBERS 10
#define LEARNED_THRESHOLD 2
#define SCORE_LIMIT (LEARNED_THRESHOLD + 2)
#define MAX_TYPED 6

typedef struct {
  int8_t score[NUM_LETTERS];  // -4..4, learned at LEARNED_THRESHOLD
  uint8_t pool;               // how many letters of the teaching order are in play
  uint8_t streak;             // letters correct in a row
  uint32_t seen;              // bit per letter already introduced (absent in 1.0 saves)
  // From here on, absent in saves from before 1.4.
  uint8_t milestones;         // bit per Milestone already celebrated
  int8_t number_score[NUM_NUMBERS];
  uint8_t number_pool;
  uint8_t number_streak;
  uint16_t number_seen;
  uint16_t best;              // most letters in one challenge
  bool numbers;               // was learning numbers when last closed
} Progress;

typedef enum { ModeLesson, ModePractice, ModeNumbers, ModeChallenge } Mode;

typedef enum {
  MilestoneNone, MilestoneQuarter, MilestoneHalf, MilestoneThreeQuarters, MilestoneLetters,
  MilestoneNumbers,
} Milestone;

typedef enum { HintNone, HintName, HintPicture } Hint;

void game_init(const Progress *saved, uint32_t (*random)(void));  // NULL starts afresh
const Progress *game_progress(void);

const char *game_word(void);
int game_position(void);      // index of the current letter in the word
char game_letter(void);       // 'A'..'Z' or '0'..'9'
const char *game_code(void);  // e.g. ".-"
const char *game_code_for(char symbol);

// Marks are typed freely, then judged together when the letter is submitted.
void game_type(char mark);  // '.' or '-'
const char *game_typed(void);
void game_clear_typed(void);
bool game_typed_matches(void);  // is what has been typed the start of the right code?
bool game_submit(void);         // true if correct; otherwise counts a mistake
bool game_letter_done(void);
bool game_advance(void);  // go to the next letter; true if a new word started

Hint game_hint(void);
int game_mistakes(void);     // on the current letter
void game_peek(void);        // reveal the picture; the letter then earns no score
bool game_introduce(void);   // true the first time ever the current letter is shown

int game_num_learned(void);
bool game_is_learned(char letter);

Mode game_mode(void);
void game_start_lesson(void);
void game_start_numbers(void);

// Challenge: any word, no hints, and no effect on what has been learned.
void game_start_challenge(void);
int game_challenge_score(void);
bool game_finish_challenge(void);  // true if that was a new best

bool game_unlocked(void);  // numbers and the challenge, once every letter is learned
int game_num_numbers_learned(void);

// The milestone just reached, once only; passing several at once gives the highest.
Milestone game_take_milestone(void);

// Practise only the letters in this mask (bit 0 = A); 0 returns to the lesson.
void game_set_practice(uint32_t letters);
uint32_t game_practice(void);
