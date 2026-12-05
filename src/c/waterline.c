// Waterline -- watchface for Emery and Gabbro.
//
// The hour fills the screen as a huge number. The minutes are a water level:
// twelve horizontal lines split the screen into 5-minute bands (thick lines at
// :15, :30 and :45), and the coloured area ends at the line for the current
// minute. The top stays black: as the hour passes, the dark pushes the colour
// down and out. Readable at a glance, even without glasses.
//
// The digits are palette bitmaps (resources/images/digit_N~round|rect.png,
// made by tools/make_digits.py). Their palette is recoloured at runtime, so the
// anti-aliased edges keep working in every theme.
// canvas_update is the only drawing entry point.

#include <pebble.h>

// ---- Layout ----------------------------------------------------------------
#define BANDS              12     // 5-minute bands
#define THICK_EVERY        3      // every 3rd line (15 min) is thick
#define THIN_LINE_H        1
#define DIGIT_GAP          2      // px between the two hour digits
#define DOT_R              3      // battery dots
#define DOT_STEP           11
#define DOT_COUNT          5
#ifdef PBL_PLATFORM_EMERY
#define THICK_LINE_H       3
#define DIGIT_OFFSET_Y     8      // digits sit a bit low, the info is on top
#define DATE_Y             2
#define STEPS_Y            22
#define DOTS_Y_FROM_BOTTOM 12
#else
#define THICK_LINE_H       3
#define DIGIT_OFFSET_Y     10
#define DATE_Y             14
#define STEPS_Y            34
#define DOTS_Y_FROM_BOTTOM 20
#endif
#define INFO_H             22
#define DATE_FONT_KEY      FONT_KEY_GOTHIC_18_BOLD
#define STEPS_FONT_KEY     FONT_KEY_GOTHIC_18

// ---- Themes ----------------------------------------------------------------
// bg (always black: the top stays dark), fill, lines over bg, lines over fill,
// digits, text
typedef struct {
  uint8_t bg, fill, line_bg, line_fill, digit, text;
} Theme;

// GColor8 argb bytes: 0b11rrggbb
#define C(hex) ((uint8_t)(0xC0 | ((((hex) >> 22) & 3) << 4) | ((((hex) >> 14) & 3) << 2) | (((hex) >> 6) & 3)))

static const Theme THEMES[] = {
  /*  0 Ocean    */ { C(0x000000), C(0x0055AA), C(0x0000AA), C(0x55AAFF), C(0xFFFFFF), C(0xFFFFFF) },
  /*  1 Lagoon   */ { C(0x000000), C(0x00AAAA), C(0x005555), C(0x55FFFF), C(0xFFFFFF), C(0xFFFFFF) },
  /*  2 Forest   */ { C(0x000000), C(0x005500), C(0x005500), C(0x55AA55), C(0xFFFFFF), C(0xFFFFFF) },
  /*  3 Mint     */ { C(0x000000), C(0x00AA55), C(0x005555), C(0x55FFAA), C(0xFFFFFF), C(0xFFFFFF) },
  /*  4 Ember    */ { C(0x000000), C(0xAA0000), C(0x550000), C(0xFF5555), C(0xFFFFFF), C(0xFFFFFF) },
  /*  5 Amber    */ { C(0x000000), C(0xAA5500), C(0x555500), C(0xFFAA00), C(0xFFFFFF), C(0xFFFFFF) },
  /*  6 Sunset   */ { C(0x000000), C(0xFF5500), C(0x550000), C(0xFFAA55), C(0xFFFFFF), C(0xFFFFFF) },
  /*  7 Violet   */ { C(0x000000), C(0x5500AA), C(0x550055), C(0xAA55FF), C(0xFFFFFF), C(0xFFFFFF) },
  /*  8 Rose     */ { C(0x000000), C(0xAA0055), C(0x550055), C(0xFF55AA), C(0xFFFFFF), C(0xFFFFFF) },
  /*  9 Lime     */ { C(0x000000), C(0x55AA00), C(0x005500), C(0xAAFF55), C(0xFFFFFF), C(0xFFFFFF) },
  /* 10 Graphite */ { C(0x000000), C(0x555555), C(0x555555), C(0xAAAAAA), C(0xFFFFFF), C(0xFFFFFF) },
};
#define THEME_COUNT        ((int)(sizeof(THEMES) / sizeof(THEMES[0])))
#define THEME_CUSTOM       99

// ---- AppMessage ------------------------------------------------------------
// Clay sends all keys in one message; 1 + 7 per key + payload.
#define INBOX_SIZE         256
#define OUTBOX_SIZE        64

// ---- Settings --------------------------------------------------------------
// Stored as a byte dump: append new fields at the END only.
#define SETTINGS_KEY       1
#define SETTINGS_VERSION   1

typedef struct {
  uint8_t version;
  uint8_t theme;          // index into THEMES or THEME_CUSTOM
  bool    show_date;
  bool    show_steps;
  bool    show_battery;
  Theme   custom;
} Settings;

static Window *s_window;
static Layer *s_canvas;
static GFont s_date_font;
static GFont s_steps_font;
static Settings s_settings;

static GBitmap *s_digits[2];
static int s_loaded_hour = -1;

static const uint32_t DIGIT_IDS[10] = {
  RESOURCE_ID_DIGIT_0, RESOURCE_ID_DIGIT_1, RESOURCE_ID_DIGIT_2, RESOURCE_ID_DIGIT_3,
  RESOURCE_ID_DIGIT_4, RESOURCE_ID_DIGIT_5, RESOURCE_ID_DIGIT_6, RESOURCE_ID_DIGIT_7,
  RESOURCE_ID_DIGIT_8, RESOURCE_ID_DIGIT_9,
};

static void settings_defaults(void) {
  s_settings.version = SETTINGS_VERSION;
  s_settings.theme = 0;
  s_settings.show_date = true;
  s_settings.show_steps = true;
  s_settings.show_battery = true;
  s_settings.custom = THEMES[0];
}

static void settings_load(void) {
  settings_defaults();
  if (persist_exists(SETTINGS_KEY)) {
    persist_read_data(SETTINGS_KEY, &s_settings, sizeof(s_settings));
  }
  if (s_settings.theme != THEME_CUSTOM && s_settings.theme >= THEME_COUNT) {
    s_settings.theme = 0;
  }
}

static void settings_save(void) {
  s_settings.version = SETTINGS_VERSION;
  persist_write_data(SETTINGS_KEY, &s_settings, sizeof(s_settings));
}

static const Theme *theme(void) {
  return s_settings.theme == THEME_CUSTOM ? &s_settings.custom : &THEMES[s_settings.theme];
}

static GColor col(uint8_t argb) {
  return (GColor){ .argb = argb };
}

// ---- Digits ----------------------------------------------------------------
static void digits_free(void) {
  for (int i = 0; i < 2; i++) {
    if (s_digits[i]) {
      gbitmap_destroy(s_digits[i]);
      s_digits[i] = NULL;
    }
  }
}

static void digits_load(int hour) {
  digits_free();
  if (hour >= 10) {
    s_digits[0] = gbitmap_create_with_resource(DIGIT_IDS[hour / 10]);
  }
  s_digits[1] = gbitmap_create_with_resource(DIGIT_IDS[hour % 10]);
  s_loaded_hour = hour;
}

// Keeps each palette entry's alpha, swaps in the theme colour.
static void digit_tint(GBitmap *bmp, uint8_t argb) {
  GBitmapFormat f = gbitmap_get_format(bmp);
  int n = (f == GBitmapFormat1BitPalette) ? 2 :
          (f == GBitmapFormat2BitPalette) ? 4 :
          (f == GBitmapFormat4BitPalette) ? 16 : 0;
  GColor *pal = gbitmap_get_palette(bmp);
  for (int i = 0; i < n; i++) {
    pal[i].argb = (pal[i].argb & 0xC0) | (argb & 0x3F);
  }
}

static int display_hour(const struct tm *t) {
  if (clock_is_24h_style()) {
    return t->tm_hour;
  }
  int h = t->tm_hour % 12;
  return h == 0 ? 12 : h;
}

// ---- Drawing ---------------------------------------------------------------
static void draw_lines(GContext *ctx, GRect b, int16_t level, const Theme *th) {
  for (int i = 1; i < BANDS; i++) {
    int16_t y = b.size.h * i / BANDS;
    bool thick = (i % THICK_EVERY) == 0;
    int16_t h = thick ? THICK_LINE_H : THIN_LINE_H;
    bool in_fill = y >= level;
    graphics_context_set_fill_color(ctx, col(in_fill ? th->line_fill : th->line_bg));
    graphics_fill_rect(ctx, GRect(0, y - h / 2, b.size.w, h), 0, GCornerNone);
  }
}

static void draw_hour(GContext *ctx, GRect b, int hour, const Theme *th) {
  if (hour != s_loaded_hour) {
    digits_load(hour);
  }
  int16_t total = 0, height = 0;
  for (int i = 0; i < 2; i++) {
    if (!s_digits[i]) continue;
    GRect r = gbitmap_get_bounds(s_digits[i]);
    total += r.size.w + (total ? DIGIT_GAP : 0);
    if (r.size.h > height) height = r.size.h;
  }
  int16_t x = (b.size.w - total) / 2;
  int16_t y = (b.size.h - height) / 2 + DIGIT_OFFSET_Y;
  graphics_context_set_compositing_mode(ctx, GCompOpSet);
  for (int i = 0; i < 2; i++) {
    if (!s_digits[i]) continue;
    GRect r = gbitmap_get_bounds(s_digits[i]);
    digit_tint(s_digits[i], th->digit);
    graphics_draw_bitmap_in_rect(ctx, s_digits[i], GRect(x, y, r.size.w, r.size.h));
    x += r.size.w + DIGIT_GAP;
  }
  graphics_context_set_compositing_mode(ctx, GCompOpAssign);
}

static void draw_info(GContext *ctx, GRect b, const struct tm *t, const Theme *th) {
  graphics_context_set_text_color(ctx, col(th->text));
  if (s_settings.show_date) {
    static char date_buf[20];
    char wd_mon[12];
    strftime(wd_mon, sizeof(wd_mon), "%a %b", t);
    snprintf(date_buf, sizeof(date_buf), "%s %d", wd_mon, t->tm_mday);
    graphics_draw_text(ctx, date_buf, s_date_font, GRect(0, DATE_Y, b.size.w, INFO_H),
                       GTextOverflowModeFill, GTextAlignmentCenter, NULL);
  }
#if defined(PBL_HEALTH)
  if (s_settings.show_steps) {
    time_t start = time_start_of_today();
    time_t end = time(NULL);
    HealthServiceAccessibilityMask m =
        health_service_metric_accessible(HealthMetricStepCount, start, end);
    if (m & HealthServiceAccessibilityMaskAvailable) {
      static char steps_buf[20];
      snprintf(steps_buf, sizeof(steps_buf), "%d steps",
               (int)health_service_sum_today(HealthMetricStepCount));
      int16_t y = s_settings.show_date ? STEPS_Y : DATE_Y;
      graphics_draw_text(ctx, steps_buf, s_steps_font, GRect(0, y, b.size.w, INFO_H),
                         GTextOverflowModeFill, GTextAlignmentCenter, NULL);
    }
  }
#endif
  if (s_settings.show_battery) {
    BatteryChargeState bs = battery_state_service_peek();
    int filled = (bs.charge_percent + 10) / 20;
    int16_t cy = b.size.h - DOTS_Y_FROM_BOTTOM;
    int16_t x0 = b.size.w / 2 - (DOT_COUNT - 1) * DOT_STEP / 2;
    graphics_context_set_fill_color(ctx, col(th->text));
    graphics_context_set_stroke_color(ctx, col(th->text));
    for (int i = 0; i < DOT_COUNT; i++) {
      GPoint p = GPoint(x0 + i * DOT_STEP, cy);
      if (i < filled || bs.is_charging) {
        graphics_fill_circle(ctx, p, DOT_R);
      } else {
        graphics_draw_circle(ctx, p, DOT_R);
      }
    }
  }
}

static void canvas_update(Layer *layer, GContext *ctx) {
  GRect b = layer_get_bounds(layer);
  const Theme *th = theme();
  time_t now = time(NULL);
  struct tm *t = localtime(&now);

  // water level: y of the current minute, 0 at the top, h at :60
  int16_t level = b.size.h * t->tm_min / 60;

  graphics_context_set_fill_color(ctx, col(th->bg));
  graphics_fill_rect(ctx, b, 0, GCornerNone);
  graphics_context_set_fill_color(ctx, col(th->fill));
  graphics_fill_rect(ctx, GRect(0, level, b.size.w, b.size.h - level), 0, GCornerNone);

  draw_lines(ctx, b, level, th);
  draw_hour(ctx, b, display_hour(t), th);
  draw_info(ctx, b, t, th);
}

// ---- Events ----------------------------------------------------------------
static void tick_handler(struct tm *tick_time, TimeUnits changed) {
  layer_mark_dirty(s_canvas);
}

static int tuple_int(const Tuple *t) {
  if (t->type == TUPLE_CSTRING) {
    int v = 0;
    for (const char *p = t->value->cstring; *p >= '0' && *p <= '9'; p++) {
      v = v * 10 + (*p - '0');
    }
    return v;
  }
  return t->value->int32;
}

static void read_color(DictionaryIterator *iter, uint32_t key, uint8_t *out) {
  Tuple *t = dict_find(iter, key);
  if (t) {
    *out = GColorFromHEX(t->value->int32).argb;
  }
}

static void inbox_received(DictionaryIterator *iter, void *context) {
  Tuple *t;
  if ((t = dict_find(iter, MESSAGE_KEY_THEME))) {
    s_settings.theme = (uint8_t)tuple_int(t);
  }
  if ((t = dict_find(iter, MESSAGE_KEY_SHOW_DATE)))    s_settings.show_date = tuple_int(t) != 0;
  if ((t = dict_find(iter, MESSAGE_KEY_SHOW_STEPS)))   s_settings.show_steps = tuple_int(t) != 0;
  if ((t = dict_find(iter, MESSAGE_KEY_SHOW_BATTERY))) s_settings.show_battery = tuple_int(t) != 0;
  read_color(iter, MESSAGE_KEY_COLOR_FILL, &s_settings.custom.fill);
  read_color(iter, MESSAGE_KEY_COLOR_LINES, &s_settings.custom.line_bg);
  read_color(iter, MESSAGE_KEY_COLOR_LINES_FILL, &s_settings.custom.line_fill);
  read_color(iter, MESSAGE_KEY_COLOR_DIGITS, &s_settings.custom.digit);
  read_color(iter, MESSAGE_KEY_COLOR_TEXT, &s_settings.custom.text);
  settings_save();
  settings_load();
  layer_mark_dirty(s_canvas);
}

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_canvas = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_canvas, canvas_update);
  layer_add_child(root, s_canvas);
}

static void window_unload(Window *window) {
  layer_destroy(s_canvas);
  digits_free();
}

static void init(void) {
  settings_load();
  s_date_font = fonts_get_system_font(DATE_FONT_KEY);
  s_steps_font = fonts_get_system_font(STEPS_FONT_KEY);

  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = window_load,
    .unload = window_unload,
  });
  window_stack_push(s_window, true);

  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);

  app_message_register_inbox_received(inbox_received);
  AppMessageResult r = app_message_open(INBOX_SIZE, OUTBOX_SIZE);
  if (r != APP_MSG_OK) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "app_message_open: %d", (int)r);
  }
}

static void deinit(void) {
  tick_timer_service_unsubscribe();
  window_destroy(s_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
