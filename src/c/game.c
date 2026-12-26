#include "game.h"
#include <string.h>
#include "words.h"

#define POOL_START 3
#define STREAK_FOR_NEW_LETTER 3
#define MISTAKES_BEFORE_NAME 3
#define MISTAKES_BEFORE_PICTURE 4
#define PRACTICE_LENGTH 5
#define NUMBER_LENGTH 4

static const char TEACHING_ORDER[] = "ETAIMSOHNCRDUKLFBPGJVQWXYZ";
static const char *const CODES[NUM_LETTERS] = {
  ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---", "-.-", ".-..", "--",
  "-.", "---", ".--.", "--.-", ".-.", "...", "-", "..-", "...-", ".--", "-..-", "-.--", "--..",
};

static const char NUMBER_ORDER[] = "1234567890";
static const char *const NUMBER_CODES[NUM_NUMBERS] = {
  "-----", ".----", "..---", "...--", "....-", ".....", "-....", "--...", "---..", "----.",
};

static Progress s_progress;
static uint32_t (*s_random)(void);
static const char *s_lesson_word, *s_next_word;
static Mode s_mode;
static uint32_t s_practice;
static char s_made_word[PRACTICE_LENGTH + 1];  // for practice and numbers
static const char *s_challenge_word;
static int s_challenge_score;
static int s_position, s_mistakes;
static char s_typed[MAX_TYPED + 1];
static bool s_done, s_peeked, s_picture;

static bool is_number(char c) { return c < 'A'; }
static uint32_t bit(char c) { return 1u << (c - (is_number(c) ? '0' : 'A')); }
static int8_t *score_of(char c) {
  return is_number(c) ? &s_progress.number_score[c - '0'] : &s_progress.score[c - 'A'];
}
static uint8_t *streak(void) {  // only the two lessons keep one
  return s_mode == ModeLesson ? &s_progress.streak
                              : s_mode == ModeNumbers ? &s_progress.number_streak : NULL;
}

bool game_is_learned(char letter) { return *score_of(letter) >= LEARNED_THRESHOLD; }

static void start_letter(void) {
  s_mistakes = 0;
  s_done = false;
  s_peeked = false;
  // Decided on arrival, so slipping below the threshold mid-letter does not give it away.
  s_picture = s_mode != ModeChallenge && !game_is_learned(game_letter());
  game_clear_typed();
}

// Like the original, one word is always queued ahead, and a new letter joins only
// after a word has been queued.
static void queue_word(void) {
  const char newest = TEACHING_ORDER[s_progress.pool - 1];
  const bool need_newest = !game_is_learned(newest);
  uint32_t allowed = 0;
  for (int i = 0; i < s_progress.pool; i++) allowed |= bit(TEACHING_ORDER[i]);
  // Reservoir sampling: every eligible word is equally likely, never the same twice running.
  const char *choice = s_next_word;
  uint32_t eligible = 0;
  for (int i = 0; i < NUM_WORDS; i++) {
    uint32_t used = 0;
    for (const char *c = WORDS[i]; *c; c++) used |= bit(*c);
    if ((used & ~allowed) || WORDS[i] == s_next_word) continue;
    if (need_newest && !(used & bit(newest))) continue;
    if (s_random() % ++eligible == 0) choice = WORDS[i];
  }
  s_next_word = choice;

  if (s_progress.pool < NUM_LETTERS && !need_newest && s_progress.streak >= STREAK_FOR_NEW_LETTER) {
    s_progress.pool++;
    s_progress.streak = 0;
  }
}

static void next_lesson_word(void) {
  s_lesson_word = s_next_word;
  queue_word();
}

// Fills the made word from a set of letters or numbers, avoiding doubles.
static void make_word(uint32_t set, char first, int length) {
  int previous = s_made_word[0] ? s_made_word[strlen(s_made_word) - 1] - first : -1;
  for (int i = 0; i < length; i++) {
    uint32_t choices = previous < 0 ? set : set & ~(1u << previous);
    if (!choices) choices = set;  // only one to choose from
    int skip = s_random() % __builtin_popcount(choices);
    while (skip--) choices &= choices - 1;
    previous = __builtin_ctz(choices);
    s_made_word[i] = first + previous;
  }
  s_made_word[length] = '\0';
}

// Numbers are taught like letters: a new one joins once the newest is learned.
static void next_number_word(void) {
  const char newest = NUMBER_ORDER[s_progress.number_pool - 1];
  const bool need_newest = !game_is_learned(newest);
  uint32_t allowed = 0;
  for (int i = 0; i < s_progress.number_pool; i++) allowed |= bit(NUMBER_ORDER[i]);
  make_word(allowed, '0', NUMBER_LENGTH);
  if (need_newest && !strchr(s_made_word, newest)) {
    s_made_word[s_random() % NUMBER_LENGTH] = newest;
  }
  if (s_progress.number_pool < NUM_NUMBERS && !need_newest &&
      s_progress.number_streak >= STREAK_FOR_NEW_LETTER) {
    s_progress.number_pool++;
    s_progress.number_streak = 0;
  }
}

static void next_word(void) {
  s_position = 0;
  switch (s_mode) {
    case ModeLesson: next_lesson_word(); break;
    case ModePractice: make_word(s_practice, 'A', PRACTICE_LENGTH); break;
    case ModeNumbers: next_number_word(); break;
    case ModeChallenge: s_challenge_word = WORDS[s_random() % NUM_WORDS]; break;
  }
}

static void start_mode(Mode mode) {
  s_mode = mode;
  if (mode != ModePractice) s_practice = 0;
  if (mode != ModeChallenge) s_progress.numbers = mode == ModeNumbers;
  s_made_word[0] = '\0';
  s_position = 0;
  if (mode != ModeLesson) next_word();  // the lesson takes up the word it left
  start_letter();
}

void game_init(const Progress *saved, uint32_t (*random)(void)) {
  s_random = random;
  memset(&s_progress, 0, sizeof(s_progress));
  if (saved) s_progress = *saved;
  if (s_progress.pool < POOL_START || s_progress.pool > NUM_LETTERS) s_progress.pool = POOL_START;
  for (char c = 'A'; c <= 'Z'; c++) {
    if (*score_of(c)) s_progress.seen |= bit(c);
  }
  if (s_progress.number_pool < POOL_START || s_progress.number_pool > NUM_NUMBERS) {
    s_progress.number_pool = POOL_START;
  }
  s_next_word = NULL;
  queue_word();
  next_lesson_word();
  start_mode(s_progress.numbers ? ModeNumbers : ModeLesson);
}

const Progress *game_progress(void) { return &s_progress; }
const char *game_word(void) {
  return s_mode == ModeLesson ? s_lesson_word : s_mode == ModeChallenge ? s_challenge_word : s_made_word;
}
int game_position(void) { return s_position; }
char game_letter(void) { return game_word()[s_position]; }
const char *game_code(void) { return game_code_for(game_letter()); }
const char *game_code_for(char c) {
  return is_number(c) ? NUMBER_CODES[c - '0'] : CODES[c - 'A'];
}
const char *game_typed(void) { return s_typed; }
void game_clear_typed(void) { s_typed[0] = '\0'; }
bool game_typed_matches(void) { return !strncmp(s_typed, game_code(), strlen(s_typed)); }
bool game_letter_done(void) { return s_done; }
int game_mistakes(void) { return s_mistakes; }

void game_type(char mark) {
  const size_t length = strlen(s_typed);
  if (s_done || length == MAX_TYPED) return;
  s_typed[length] = mark;
  s_typed[length + 1] = '\0';
}

bool game_submit(void) {
  if (s_done) return true;
  if (s_mode == ModeChallenge) {
    s_done = !strcmp(s_typed, game_code());
    s_challenge_score += s_done;
    if (!s_done) game_clear_typed();
    return s_done;
  }
  int8_t *score = score_of(game_letter());
  if (strcmp(s_typed, game_code())) {
    s_mistakes++;
    if (streak()) *streak() = 0;
    if (*score > -SCORE_LIMIT) (*score)--;
    game_clear_typed();
    return false;
  }
  s_done = true;
  if (!s_peeked) {
    if (*score < SCORE_LIMIT) (*score)++;
    if (streak() && *streak() < UINT8_MAX) ++*streak();
  }
  return true;
}

bool game_advance(void) {
  const bool new_word = game_word()[++s_position] == '\0';
  if (new_word) next_word();
  start_letter();
  return new_word;
}

Hint game_hint(void) {
  if (s_picture || s_peeked || s_mistakes >= MISTAKES_BEFORE_PICTURE) return HintPicture;
  return s_mistakes >= MISTAKES_BEFORE_NAME ? HintName : HintNone;
}

void game_peek(void) {
  if (s_done || s_mode == ModeChallenge || game_hint() == HintPicture) return;
  s_peeked = true;
  if (streak()) *streak() = 0;
}

bool game_introduce(void) {
  const char c = game_letter();
  const uint32_t seen = is_number(c) ? s_progress.number_seen : s_progress.seen;
  if (is_number(c)) s_progress.number_seen |= bit(c);
  else s_progress.seen |= bit(c);
  return !(seen & bit(c));
}

int game_num_learned(void) {
  int n = 0;
  for (char c = 'A'; c <= 'Z'; c++) n += game_is_learned(c);
  return n;
}

int game_num_numbers_learned(void) {
  int n = 0;
  for (char c = '0'; c <= '9'; c++) n += game_is_learned(c);
  return n;
}

void game_set_practice(uint32_t letters) {
  if (letters == s_practice) return;
  s_practice = letters;
  start_mode(letters ? ModePractice : ModeLesson);
}

uint32_t game_practice(void) { return s_practice; }

Mode game_mode(void) { return s_mode; }
void game_start_lesson(void) { start_mode(ModeLesson); }
void game_start_numbers(void) { start_mode(ModeNumbers); }

void game_start_challenge(void) {
  s_challenge_score = 0;
  start_mode(ModeChallenge);
}

int game_challenge_score(void) { return s_challenge_score; }

bool game_finish_challenge(void) {
  if (s_challenge_score <= s_progress.best) return false;
  s_progress.best = s_challenge_score;
  return true;
}

bool game_unlocked(void) {
  return s_progress.milestones & (1 << MilestoneLetters) || game_num_learned() == NUM_LETTERS;
}

Milestone game_take_milestone(void) {
  Milestone reached = MilestoneNone;
  if (s_mode == ModeNumbers) {
    if (game_num_numbers_learned() == NUM_NUMBERS) reached = MilestoneNumbers;
  } else if (s_mode != ModeChallenge) {
    const int learned = game_num_learned();
    reached = learned == NUM_LETTERS ? MilestoneLetters
              : learned >= 20 ? MilestoneThreeQuarters
              : learned >= 13 ? MilestoneHalf
              : learned >= 7 ? MilestoneQuarter : MilestoneNone;
  }
  if (!reached || s_progress.milestones & (1 << reached)) return MilestoneNone;
  s_progress.milestones |= 1 << reached;
  if (reached <= MilestoneLetters) s_progress.milestones |= (1 << reached) - 1;
  return reached;
}
