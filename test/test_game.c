// Built and run by build.sh.
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"

static uint32_t rnd(void) { return (uint32_t)rand(); }
static void type(const char *code) { while (*code) game_type(*code++); }
static bool right(void) { type(game_code()); return game_submit(); }
static bool wrong(void) { type("......"); return game_submit(); }
static int score(char l) { return game_progress()->score[l - 'A']; }
static void start(int value) {  // everything in play, every letter at this score
  Progress p = {.pool = 26};
  memset(p.score, value, sizeof(p.score));
  game_init(&p, rnd);
}

int main(void) {
  for (int seed = 0; seed < 300; seed++) {  // a perfect learner meets and learns every letter
    srand(seed);
    game_init(NULL, rnd);
    int letters = 0, introduced = 0;
    while (game_num_learned() < NUM_LETTERS) {
      const char *word = game_word();
      assert((game_hint() == HintPicture) == !game_is_learned(game_letter()));
      introduced += game_introduce();
      assert(!game_introduce());
      assert(right() && game_letter_done());
      if (game_advance()) assert(game_word() != word);
      assert(++letters < 5000);
    }
    assert(game_progress()->pool == NUM_LETTERS && introduced == NUM_LETTERS);
    if (!seed) printf("perfect learner: %d letters to learn all 26\n", letters);
  }

  // Nothing is judged until submitted; a partial or overlong code is wrong.
  start(2);
  char l = game_letter();
  type("......");
  game_type('-');
  assert(strlen(game_typed()) == MAX_TYPED && !game_typed_matches() && score(l) == 2);
  assert(!game_submit() && score(l) == 1 && !*game_typed());
  assert(game_hint() == HintNone);  // below the threshold now, but not given away
  start(4);
  while (strlen(game_code()) < 2) { right(); game_advance(); }
  game_type(game_code()[0]);
  assert(game_typed_matches() && !game_submit());

  // Name after three mistakes, picture after four, score bottoms out at -4.
  start(4);
  l = game_letter();
  for (int i = 1; i <= 20; i++) {
    assert(!wrong());
    assert(game_hint() == (i < 3 ? HintNone : i == 3 ? HintName : HintPicture));
  }
  assert(score(l) == -4 && game_progress()->streak == 0);

  // Peeking shows the picture but earns nothing.
  start(3);
  l = game_letter();
  game_peek();
  assert(game_hint() == HintPicture && right() && score(l) == 3);

  // Practice uses only the chosen letters, scores them, and leaves the lesson alone.
  game_init(NULL, rnd);
  const char *lesson = game_word();
  game_set_practice(1u << ('Q' - 'A') | 1u << ('Z' - 'A'));
  for (int i = 0; i < 40; i++) {
    const char before = game_letter();
    assert(before == 'Q' || before == 'Z');
    right();
    game_advance();
    assert(game_letter() != before);
  }
  assert(score('Q') == 4 && score('Z') == 4);
  assert(game_progress()->pool == 3 && game_progress()->streak == 0);
  game_set_practice(1);
  assert(!strcmp(game_word(), "AAAAA"));
  game_set_practice(0);
  assert(game_word() == lesson && game_position() == 0);

  // Milestones: once each, highest first, and only by learning letters.
  const int counts[] = {6, 7, 12, 13, 19, 20, 25, 26};
  const Milestone expected[] = {0, MilestoneQuarter, 0, MilestoneHalf, 0, MilestoneThreeQuarters, 0, MilestoneLetters};
  Progress m = {.pool = 26};
  for (int i = 0; i < 8; i++) {
    for (int c = 0; c < NUM_LETTERS; c++) m.score[c] = c < counts[i] ? 2 : 0;
    game_init(&m, rnd);
    assert(game_unlocked() == (counts[i] == 26));
    assert(game_take_milestone() == expected[i] && !game_take_milestone());
    m = *game_progress();
  }
  Progress all = {.pool = 26};  // someone who finished before milestones existed
  memset(all.score, 4, sizeof(all.score));
  game_init(&all, rnd);
  assert(game_take_milestone() == MilestoneLetters && !game_take_milestone());

  // Numbers: a perfect learner gets all ten without touching the letters.
  for (int seed = 0; seed < 100; seed++) {
    srand(seed);
    game_init(NULL, rnd);
    game_start_numbers();
    int taps = 0;
    while (game_num_numbers_learned() < NUM_NUMBERS) {
      assert(strlen(game_word()) == 4 && strlen(game_code()) == 5);
      assert(game_hint() == (game_is_learned(game_letter()) ? HintNone : HintPicture));
      right();
      game_advance();
      assert(++taps < 1000);
    }
    assert(game_take_milestone() == MilestoneNumbers && !game_take_milestone());
    assert(game_num_learned() == 0 && game_progress()->pool == 3 && game_progress()->streak == 0);
    Progress saved = *game_progress();  // reopening carries on with numbers
    game_init(&saved, rnd);
    assert(game_mode() == ModeNumbers);
  }

  // Challenge: no hints, no effect on learning, keeps the best.
  start(1);
  Progress before = *game_progress();
  game_start_challenge();
  for (int i = 0; i < 30; i++) {
    assert(!wrong() && game_hint() == HintNone);
    game_peek();
    assert(game_hint() == HintNone && right());
    game_advance();
  }
  assert(game_challenge_score() == 30 && game_take_milestone() == MilestoneNone);
  assert(!memcmp(before.score, game_progress()->score, sizeof(before.score)));
  assert(game_finish_challenge() && !game_finish_challenge() && game_progress()->best == 30);
  game_start_challenge();
  assert(game_challenge_score() == 0);
  game_start_lesson();
  assert(game_mode() == ModeLesson && game_hint() == HintPicture);

  // Corrupt saves are repaired; 1.0 saves have no seen mask, so it is inferred.
  Progress p = {.pool = 200};
  p.score['T' - 'A'] = 1;
  game_init(&p, rnd);
  assert(game_progress()->pool == 3 && game_progress()->seen == 1u << ('T' - 'A'));
  puts("all tests passed");
}
