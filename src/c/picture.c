#include "picture.h"
#include "glyphs.h"

#define STRETCH 700  // how far the trailing edge lags the leading one, in thousandths

static const char *const NAMES[26] = {
  "Archery", "Banjo", "Candy", "Dog", "Eye", "Firetruck", "Giraffe", "Hippo", "Insect",
  "Jet", "Kite", "Laboratory", "Mustache", "Net", "Orchestra", "Paddle", "Quarterback",
  "Robot", "Submarine", "Tape", "Unicorn", "Vacuum", "Wand", "X-ray", "Yard", "Zebra",
};
static const uint32_t ICONS[26] = {
  RESOURCE_ID_ICON_A, RESOURCE_ID_ICON_B, RESOURCE_ID_ICON_C, RESOURCE_ID_ICON_D,
  RESOURCE_ID_ICON_E, RESOURCE_ID_ICON_F, RESOURCE_ID_ICON_G, RESOURCE_ID_ICON_H,
  RESOURCE_ID_ICON_I, RESOURCE_ID_ICON_J, RESOURCE_ID_ICON_K, RESOURCE_ID_ICON_L,
  RESOURCE_ID_ICON_M, RESOURCE_ID_ICON_N, RESOURCE_ID_ICON_O, RESOURCE_ID_ICON_P,
  RESOURCE_ID_ICON_Q, RESOURCE_ID_ICON_R, RESOURCE_ID_ICON_S, RESOURCE_ID_ICON_T,
  RESOURCE_ID_ICON_U, RESOURCE_ID_ICON_V, RESOURCE_ID_ICON_W, RESOURCE_ID_ICON_X,
  RESOURCE_ID_ICON_Y, RESOURCE_ID_ICON_Z,
};
static const char *const NUMBER_NAMES[] = {
  "Zero", "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine",
};

static Layer *s_layer;
static char s_symbol;
static const char *s_code;
static GDrawCommandImage *s_icon;
static GPoint *s_icon_points;  // the icon's own points, which the stretch displaces
static enum { PhaseIdle, PhaseOut, PhaseIn } s_phase;
static int s_phase_progress;  // 0 to 1000
static Animation *s_animation;
static PictureDone s_done;

void picture_attach(Layer *layer) { s_layer = layer; }

const char *picture_name(char symbol) {
  return symbol < 'A' ? NUMBER_NAMES[symbol - '0'] : NAMES[symbol - 'A'];
}

void picture_unload(void) {
  if (s_icon) gdraw_command_image_destroy(s_icon);
  s_icon = NULL;
  free(s_icon_points);
  s_icon_points = NULL;
}

void picture_load(char symbol, const char *code) {
  s_symbol = symbol;
  s_code = code;
  picture_unload();
  if (symbol < 'A') return;  // numbers have no icon
  s_icon = gdraw_command_image_create_with_resource(ICONS[symbol - 'A']);
  if (!s_icon) return;
  GDrawCommandList *list = gdraw_command_image_get_command_list(s_icon);
  const int commands = gdraw_command_list_get_num_commands(list);
  int total = 0;
  for (int i = 0; i < commands; i++) {
    total += gdraw_command_get_num_points(gdraw_command_list_get_command(list, i));
  }
  s_icon_points = malloc(total * sizeof(GPoint));
  if (!s_icon_points) return;
  GPoint *out = s_icon_points;
  for (int i = 0; i < commands; i++) {
    GDrawCommand *command = gdraw_command_list_get_command(list, i);
    const int points = gdraw_command_get_num_points(command);
    for (int j = 0; j < points; j++) *out++ = gdraw_command_get_point(command, j);
  }
}

// ---------------------------------------------------------------- movement

// Pebble's stretch: everything travels left, the leading edge first and the rest catching
// up, so shapes lengthen as they go. x is a position within the picture.
int picture_stretch(int x) {
  if (s_phase == PhaseIdle) return 0;
  const int distance = PBL_DISPLAY_WIDTH / 2 + ICON_SIZE / 2 + 24;
  int p = s_phase_progress * (1000 + STRETCH) / 1000 - STRETCH * x / ICON_SIZE;
  p = p < 0 ? 0 : p > 1000 ? 1000 : p;
  if (s_phase == PhaseOut) return -distance * (p * p / 1000) / 1000;
  // Arrive slightly past the mark, then settle back.
  const int q = p - 1000, square = q * q / 1000, cube = square * q / 1000;
  return -distance * (19 * cube + 9 * square) / 10000;
}

static void update(Animation *animation, const AnimationProgress progress) {
  s_phase_progress = progress * 1000 / ANIMATION_NORMALIZED_MAX;
  layer_mark_dirty(s_layer);
}

static void stopped(Animation *animation, bool finished, void *context) {
  if (animation != s_animation) return;  // replaced or cancelled
  s_animation = NULL;
  s_phase = PhaseIdle;
  layer_mark_dirty(s_layer);
  if (s_done) s_done();
}

void picture_cancel(void) {
  Animation *animation = s_animation;
  s_animation = NULL;
  s_phase = PhaseIdle;
  if (animation) animation_unschedule(animation);
}

static void start(int phase, int duration, PictureDone done) {
  static const AnimationImplementation s_implementation = {.update = update};
  picture_cancel();
  s_phase = phase;
  s_phase_progress = 0;
  s_done = done;
  s_animation = animation_create();
  animation_set_implementation(s_animation, &s_implementation);
  animation_set_duration(s_animation, duration);
  animation_set_curve(s_animation, AnimationCurveLinear);  // picture_stretch() does the easing
  animation_set_handlers(s_animation, (AnimationHandlers){.stopped = stopped}, NULL);
  animation_schedule(s_animation);
}

void picture_enter(int duration_ms, PictureDone done) { start(PhaseIn, duration_ms, done); }
void picture_leave(int duration_ms, PictureDone done) { start(PhaseOut, duration_ms, done); }
bool picture_leaving(void) { return s_phase == PhaseOut; }

// ---------------------------------------------------------------- drawing

void draw_stroke(GContext *ctx, GPoint a, GPoint b, int width, GColor colour) {
  graphics_context_set_stroke_color(ctx, colour);
  graphics_context_set_stroke_width(ctx, width);
  graphics_draw_line(ctx, a, b);
}

void draw_disc(GContext *ctx, GPoint c, int radius, GColor colour) {
  graphics_context_set_fill_color(ctx, colour);
  graphics_fill_circle(ctx, c, radius);
}

// One stretch of outline, in eighths of a pixel. Pebble's thick lines are exact but slow
// (nearly all the cost of a picture), so moving ones are drawn as filled shapes instead.
static void draw_segment(GContext *ctx, GPoint a, GPoint b, int width, GColor colour) {
  if (s_phase == PhaseIdle) {
    draw_stroke(ctx, GPoint(a.x / 8, a.y / 8), GPoint(b.x / 8, b.y / 8), width, colour);
    return;
  }
  const int half = 4 * width;
  const int left = (a.x < b.x ? a.x : b.x) - half + 4, right = (a.x < b.x ? b.x : a.x) + half + 4;
  if (right < 0 || left > PBL_DISPLAY_WIDTH * 8) return;  // off screen
  graphics_context_set_fill_color(ctx, colour);
  const int dx = b.x - a.x, dy = b.y - a.y;
  if (!dx || !dy) {
    const int top = (a.y < b.y ? a.y : b.y) - half + 4, bottom = (a.y < b.y ? b.y : a.y) + half + 4;
    const int x = left >> 3, y = top >> 3;
    graphics_fill_rect(ctx, GRect(x, y, (right >> 3) - x, (bottom >> 3) - y), width / 2, GCornersAll);
    return;
  }
  // A slanted box, a little longer than the line to cover the joints.
  const int ax = abs(dx), ay = abs(dy);
  const int length = ax > ay ? ax + ay * 3 / 8 : ay + ax * 3 / 8;  // close enough to the root
  const int nx = -dy * half / length, ny = dx * half / length;
  const int ex = dx * half / length / 2, ey = dy * half / length / 2;
#define CORNER(p, sign, end) \
  GPoint((p.x + sign * nx + end * ex + 4) >> 3, (p.y + sign * ny + end * ey + 4) >> 3)
  GPoint corners[] = {CORNER(a, 1, -1), CORNER(b, 1, 1), CORNER(b, -1, 1), CORNER(a, -1, -1)};
#undef CORNER
  GPath path = {.num_points = ARRAY_LENGTH(corners), .points = corners};
  gpath_draw_filled(ctx, &path);
}

// Moves the picture to where it belongs on screen, stretch included.
static void pose_icon(GDrawCommandList *list, GPoint origin) {
  const GPoint *in = s_icon_points;
  if (!in) return;
  const int commands = gdraw_command_list_get_num_commands(list);
  for (int i = 0; i < commands; i++) {
    GDrawCommand *command = gdraw_command_list_get_command(list, i);
    const int points = gdraw_command_get_num_points(command);
    // Paths are in eighths of a pixel, circles in whole ones.
    const int unit = gdraw_command_get_type(command) == GDrawCommandTypeCircle ? 1 : 8;
    for (int j = 0; j < points; j++, in++) {
      gdraw_command_set_point(command, j, GPoint(in->x + (origin.x + picture_stretch(in->x / unit)) * unit, in->y + origin.y * unit));
    }
  }
}

static void draw_moving_command(GContext *ctx, GDrawCommand *command) {
  const int width = gdraw_command_get_stroke_width(command);
  gdraw_command_set_stroke_width(command, 0);
  gdraw_command_draw(ctx, command);  // just the fill
  gdraw_command_set_stroke_width(command, width);
  if (!width || gdraw_command_get_type(command) == GDrawCommandTypeCircle) return;
  const GColor colour = gdraw_command_get_stroke_color(command);
  const int points = gdraw_command_get_num_points(command);
  GPoint last = gdraw_command_get_point(command, 0);
  for (int i = 1; i < points; i++) {
    const GPoint next = gdraw_command_get_point(command, i);
    draw_segment(ctx, last, next, width, colour);
    last = next;
  }
  if (!gdraw_command_get_path_open(command)) {
    draw_segment(ctx, last, gdraw_command_get_point(command, 0), width, colour);
  }
}

static void draw_icon(GContext *ctx, GPoint origin, MarkLit lit) {
  if (!s_icon) return;
  // The marks are the last commands of every icon, in signalling order.
  GDrawCommandList *list = gdraw_command_image_get_command_list(s_icon);
  pose_icon(list, origin);
  const int count = strlen(s_code);
  const int first = gdraw_command_list_get_num_commands(list) - count;
  for (int i = 0; i < count; i++) {
    GDrawCommand *mark = gdraw_command_list_get_command(list, first + i);
    const GColor colour =
        PBL_IF_COLOR_ELSE(lit(i) ? GColorDukeBlue : GColorOrange, GColorBlack);
    if (gdraw_command_get_type(mark) == GDrawCommandTypeCircle) {
      gdraw_command_set_fill_color(mark, colour);
    } else {
      gdraw_command_set_stroke_color(mark, colour);
    }
  }
  if (s_phase == PhaseIdle) {
    gdraw_command_list_draw(ctx, list);
  } else {
    for (int i = 0; i < first + count; i++) {
      draw_moving_command(ctx, gdraw_command_list_get_command(list, i));
    }
  }

#ifdef PBL_BW
  // Without colour, marks still to be entered are drawn hollow.
  for (int i = 0; i < count; i++) {
    if (lit(i)) continue;
    GDrawCommand *mark = gdraw_command_list_get_command(list, first + i);
    GPoint a = gdraw_command_get_point(mark, 0);
    if (gdraw_command_get_type(mark) == GDrawCommandTypeCircle) {
      draw_disc(ctx, a, gdraw_command_get_radius(mark) - 2, GColorWhite);
    } else {
      draw_segment(ctx, a, gdraw_command_get_point(mark, 1), 3, GColorWhite);
    }
  }
#endif
}

static int hex(char c) { return c <= '9' ? c - '0' : c - 'A' + 10; }

static void draw_glyph(GContext *ctx, GPoint origin, int top, int unit, int width) {
  const int left = (ICON_SIZE - GLYPH_W * unit) / 2;
  bool joined = false;
  GPoint last = GPointZero;
  const char *c = s_symbol < 'A' ? NUMBER_GLYPHS[s_symbol - '0'] : GLYPHS[s_symbol - 'A'];
  while (*c) {
    if (*c == ' ') {
      joined = false;
      c++;
      continue;
    }
    const int x = left + hex(c[0]) * unit, y = top + hex(c[1]) * unit;
    const GPoint point = GPoint((origin.x + x + picture_stretch(x)) * 8, (origin.y + y) * 8);
    if (joined) draw_segment(ctx, last, point, width, GColorBlack);
    last = point;
    joined = true;
    c += 2;
  }
}

// Every number is five marks, so its hint is the number above them: the pattern is the lesson.
static void draw_number_hint(GContext *ctx, GPoint origin, MarkLit lit) {
  const int w = ICON_SIZE * 7 / 80, gap = ICON_SIZE / 40, y = ICON_SIZE * 71 / 80;
  draw_glyph(ctx, origin, ICON_SIZE / 16, PBL_IF_COLOR_ELSE(8, 4), PBL_IF_COLOR_ELSE(15, 8));
  int total = -gap;
  for (const char *c = s_code; *c; c++) total += gap + (*c == '-' ? 2 * w : w);
  int x = (ICON_SIZE - total) / 2 + w / 2;
  for (int i = 0; s_code[i]; i++) {
    const int run = s_code[i] == '-' ? w : 0;
    const GPoint a = GPoint(origin.x + x + picture_stretch(x), origin.y + y);
    const GPoint b = GPoint(origin.x + x + run + picture_stretch(x + run), origin.y + y);
    const GColor colour = PBL_IF_COLOR_ELSE(lit(i) ? GColorDukeBlue : GColorOrange, GColorBlack);
    for (int hollow = 0; hollow <= PBL_IF_BW_ELSE(!lit(i), 0); hollow++) {
      const int size = hollow ? 3 : w;
      const GColor paint = hollow ? GColorWhite : colour;
      if (run) draw_segment(ctx, GPoint(a.x * 8, a.y * 8), GPoint(b.x * 8, b.y * 8), size, paint);
      else draw_disc(ctx, a, size / 2, paint);
    }
    x += run + w + gap;
  }
}

void picture_draw_hint(GContext *ctx, GPoint origin, MarkLit lit) {
  if (s_symbol < 'A') draw_number_hint(ctx, origin, lit);
  else draw_icon(ctx, origin, lit);
}

void picture_draw_symbol(GContext *ctx, GPoint origin) {
  const int unit = PBL_IF_COLOR_ELSE(10, 5);
  draw_glyph(ctx, origin, (ICON_SIZE - GLYPH_H * unit) / 2, unit, PBL_IF_COLOR_ELSE(18, 9));
}
