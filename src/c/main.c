#include <pebble.h>
#include "layouts.auto.h"

static Window *s_window;
static GBitmap *s_art;
// Zero values are the original face, following the watch's time preference.
enum { LOGO_CASIO, LOGO_PEBBLE, LOGO_NONE };
enum { FORMAT_WATCH, FORMAT_12H, FORMAT_24H };
// Keep the two retained patterns' IDs so existing selections survive upgrades.
enum { SEGMENTS_OFF = 0, SEGMENTS_LIGHT = 4, SEGMENTS_DARK = 6 };

static uint8_t segment_shade(uint8_t value) {
  switch (value) {
    case 1: case 5: case SEGMENTS_LIGHT: return SEGMENTS_LIGHT;
    case 2: case 3: case SEGMENTS_DARK: return SEGMENTS_DARK;
    default: return SEGMENTS_OFF;
  }
}
// Keep the original display-size values for existing settings and the Large message key.
enum { SIZE_SMALL = 0, SIZE_XLARGE = 1, SIZE_LARGE = 2, SIZE_MEDIUM = 3 };
enum { PREFS_KEY = 1 };
typedef struct {
  uint8_t logo, format, hide_wr, hide_buttons, hide_battery, hide_indicator, display_size;
  uint8_t reserved; // Former background preference. Preserve older settings on upgrade.
  uint8_t segments;
  uint8_t hide_leading_zero;
  // Appended so shorter records from previous versions keep the classic colors.
  uint8_t case_color, print_color, trim_color, lcd_color, digit_color;
  uint8_t legacy_badge; // Keep the previous record length for upgrades.
} Settings;
static Settings s_settings = {
  .display_size = SIZE_MEDIUM, .print_color = 63, .trim_color = 63, .lcd_color = 63,
};

static GColor color(uint8_t rgb) {
  return (GColor){ .argb = 0xc0 | rgb };
}

#ifdef PBL_COLOR
// The 2-bit sheet contains four gray levels. Reuse its original indices even
// when a custom palette maps several of them to the same display color.
static uint8_t s_levels[4];

static GColor blend(GColor a, GColor b, int level) {
  if (level == 0) return a;
  if (level == 3) return b;
  const int rest = 3 - level;
  return (GColor){
    .r = (a.r * rest + b.r * level + 1) / 3,
    .g = (a.g * rest + b.g * level + 1) / 3,
    .b = (a.b * rest + b.b * level + 1) / 3,
    .a = 3,
  };
}

static void recolor(GColor black, GColor white) {
  GColor *palette = gbitmap_get_palette(s_art);
  for (int i = 0; i < 4; i++) {
    palette[i] = blend(black, white, s_levels[i]);
  }
}
#endif

static void read_option(DictionaryIterator *inbox, uint32_t key, uint8_t *value, uint8_t max) {
  Tuple *item = dict_find(inbox, key);
  if (!item || (item->type != TUPLE_INT && item->type != TUPLE_UINT)) {
    return;
  }
  uint32_t n;
  switch (item->length) {
    case 1: n = item->value->uint8; break;
    case 2: n = item->value->uint16; break;
    case 4: n = item->value->uint32; break;
    default: return;
  }
  if (n <= max) {
    *value = n;
  }
}

static void settings_received(DictionaryIterator *inbox, void *context) {
  Settings next = s_settings;
  read_option(inbox, MESSAGE_KEY_Logo, &next.logo, LOGO_NONE);
  read_option(inbox, MESSAGE_KEY_Format, &next.format, FORMAT_24H);
  read_option(inbox, MESSAGE_KEY_HideWR, &next.hide_wr, 1);
  read_option(inbox, MESSAGE_KEY_HideButtons, &next.hide_buttons, 1);
  read_option(inbox, MESSAGE_KEY_HideBattery, &next.hide_battery, 1);
  read_option(inbox, MESSAGE_KEY_HideIndicator, &next.hide_indicator, 1);
  read_option(inbox, MESSAGE_KEY_Large, &next.display_size, SIZE_MEDIUM);
  read_option(inbox, MESSAGE_KEY_Segments, &next.segments, SEGMENTS_DARK);
  read_option(inbox, MESSAGE_KEY_HideLeadingZero, &next.hide_leading_zero, 1);
#ifdef PBL_COLOR
  read_option(inbox, MESSAGE_KEY_CaseColor, &next.case_color, 63);
  read_option(inbox, MESSAGE_KEY_PrintColor, &next.print_color, 63);
  read_option(inbox, MESSAGE_KEY_TrimColor, &next.trim_color, 63);
  read_option(inbox, MESSAGE_KEY_LcdColor, &next.lcd_color, 63);
  read_option(inbox, MESSAGE_KEY_DigitColor, &next.digit_color, 63);
  if (next.lcd_color == next.digit_color) {
    next.lcd_color = s_settings.lcd_color;
    next.digit_color = s_settings.digit_color;
  }
#endif
  next.segments = segment_shade(next.segments);
  if (memcmp(&next, &s_settings, sizeof(next)) != 0) {
    s_settings = next;
    persist_write_data(PREFS_KEY, &s_settings, sizeof(s_settings));
    layer_mark_dirty(window_get_root_layer(s_window));
  }
}

// Each row in resources/classico.svg has its own cell size. Moving the bounds
// selects a sprite without allocating a new bitmap on every minute tick.
static void draw_sprite(GContext *ctx, GRect src, int x, int y) {
  gbitmap_set_bounds(s_art, src);
  graphics_draw_bitmap_in_rect(ctx, s_art, GRect(x, y, src.size.w, src.size.h));
}

static const Layout *layout(void) {
#if defined(PBL_PLATFORM_FLINT)
  return &flint;
#elif defined(PBL_PLATFORM_EMERY)
  return &emery;
#else
  switch (s_settings.display_size) {
    case SIZE_XLARGE: return &xlarge;
    case SIZE_LARGE: return &large;
    case SIZE_SMALL: return &gabbro;
    default: return &medium;
  }
#endif
}

static void draw_bezel(GContext *ctx, const Layout *l) {
  const int cx = l->width / 2;
  const int rule_width = l->width - 2 * l->ruleX;
  if (s_settings.logo != LOGO_NONE) {
    const bool pebble = s_settings.logo == LOGO_PEBBLE;
    if (l == &flint) {
      draw_sprite(ctx, GRect(pebble ? 72 : 0, 576, 70, 18), cx - 35, l->logoY);
    } else {
      draw_sprite(ctx, GRect(60, pebble ? 290 : 0, 100, pebble ? 24 : 20),
                  cx - 50, l->logoY - (pebble ? 4 : 0));
    }
  }
  if (!s_settings.hide_buttons) {
    const int right = l->width - l->ruleX;
    draw_sprite(ctx, GRect(21, 28, 40, 7), l->ruleX, l->buttonsY);
    draw_sprite(ctx, GRect(175, 28, 24, 7), right - 24, l->buttonsY);
    draw_sprite(ctx, GRect(158, 45, 41, 7), right - 41, l->downY);
  }
  graphics_context_set_fill_color(ctx, color(s_settings.trim_color));
  if (s_settings.logo != LOGO_NONE || !s_settings.hide_buttons) {
    graphics_fill_rect(ctx, GRect(l->ruleX, l->ruleY, rule_width, 1), 0, GCornerNone);
  }
  if (!s_settings.hide_wr) {
    draw_sprite(ctx, GRect(40, 54, 142, 22), cx - 70, l->wrY);
    // The badge sprite already includes part of each rule. Tint both ends.
    const int length = rule_width / 2 - 30;
    graphics_fill_rect(ctx, GRect(l->ruleX, l->wrY + 2, length, 1), 0, GCornerNone);
    graphics_fill_rect(ctx, GRect(cx + 30, l->wrY + 2, length, 1), 0, GCornerNone);
  } else if (!s_settings.hide_buttons) {
    graphics_fill_rect(ctx, GRect(l->ruleX, l->wrY + 2, rule_width, 1), 0, GCornerNone);
  }

  const uint8_t rings[] = {s_settings.trim_color, s_settings.case_color, s_settings.lcd_color};
  for (int i = 0; i < 3; i++) {
    const int inset = i * l->stroke;
    int x = l->frameX + inset, y = l->frameY + inset;
    GRect panel = GRect(x, y, l->width - 2 * x, l->height - 2 * y);
    graphics_context_set_fill_color(ctx, color(rings[i]));
    graphics_fill_rect(ctx, panel, l->radius - inset, GCornersAll);
  }
}

// A dotted 8 contains every segment. Blend it between the LCD and digit colors,
// making the white sprite background transparent only for the second pass.
static void draw_time_digit(GContext *ctx, const Layout *l, int value, int x, int y) {
  const int stride = l == &xlarge ? 44 : l->digitW;
  const GRect digit = GRect(stride * (value % 5), l->digitRow + l->digitH * (value / 5),
                            l->digitW, l->digitH);
#ifdef PBL_COLOR
  if (s_settings.segments != SEGMENTS_OFF) {
    const GRect eight = GRect(l->inactiveX, l->inactiveY, l->digitW, l->digitH);
    const GColor ink = color(s_settings.digit_color);
    const GColor lcd = color(s_settings.lcd_color);
    const int level = s_settings.segments == SEGMENTS_DARK ? 2 : 1;
    recolor(blend(lcd, ink, level), lcd);
    draw_sprite(ctx, eight, x, y);
    recolor(ink, GColorClear);
    graphics_context_set_compositing_mode(ctx, GCompOpSet);
    draw_sprite(ctx, digit, x, y);
    graphics_context_set_compositing_mode(ctx, GCompOpAssign);
    recolor(ink, lcd);
    return;
  }
#endif
  draw_sprite(ctx, digit, x, y);
}

static void draw_time(GContext *ctx, const Layout *l, const struct tm *now, int y, bool show_header) {
  const bool use_24h = s_settings.format == FORMAT_WATCH ? clock_is_24h_style() :
                       s_settings.format == FORMAT_24H;
  const int hour = use_24h ? now->tm_hour : (now->tm_hour + 11) % 12 + 1;
  if (show_header && !s_settings.hide_indicator) {
    const int indicator = use_24h ? 0 : (now->tm_hour < 12 ? 1 : 2);
    if (l == &flint) {
      draw_sprite(ctx, GRect(180, 508 + 10 * indicator, 19, 8), l->left, l->indicatorBaseline - 8);
    } else {
      draw_sprite(ctx, GRect(180, 242 + 26 * indicator, 24, 10), l->left, l->indicatorBaseline - 10);
    }
  }
  if (hour >= 10 || (use_24h && !s_settings.hide_leading_zero)) {
    draw_time_digit(ctx, l, hour / 10, l->left, y);
  }
  draw_time_digit(ctx, l, hour % 10, l->second, y);
  draw_time_digit(ctx, l, now->tm_min / 10, l->width - l->second - l->digitW + (l == &xlarge), y);
  draw_time_digit(ctx, l, now->tm_min % 10, l->width - l->left - l->digitW, y);
  const int x = (l->width - l->dot + 1) / 2;
  const int dot_y = y + l->dotY - l->digitY;
  graphics_fill_rect(ctx, GRect(x, dot_y, l->dot, l->dot), 1, GCornersAll);
  graphics_fill_rect(ctx, GRect(x, dot_y + l->dotGap, l->dot, l->dot), 1, GCornersAll);
}

static void draw_date(GContext *ctx, const Layout *l, const struct tm *now) {
  const int day = now->tm_wday;
  const int right = l->width - l->left;
  if (l == &flint) {
    draw_sprite(ctx, GRect(42 * (day % 3), 526 + (day / 3 * 52 + 1) / 3, 34, 14),
                right - 62, l->dateBaseline - 14);
    draw_sprite(ctx, GRect(14 * (now->tm_mday / 10), 508, 10, 14), right - 22, l->dateBaseline - 14);
    draw_sprite(ctx, GRect(14 * (now->tm_mday % 10), 508, 10, 14), right - 10, l->dateBaseline - 14);
  } else {
    draw_sprite(ctx, GRect(60 * (day % 3), 238 + 26 * (day / 3), 48, 21), right - 88, l->dateBaseline - 21);
    draw_sprite(ctx, GRect(20 * (now->tm_mday / 10), 212, 14, 21), right - 31, l->dateBaseline - 21);
    draw_sprite(ctx, GRect(20 * (now->tm_mday % 10), 212, 14, 21), right - 14, l->dateBaseline - 21);
  }
}

static void draw_battery(GContext *ctx, const Layout *l) {
  const int percent = battery_state_service_peek().charge_percent;
  const int bars = (percent + 19) / 20;
  int x = l->left;
  for (int i = 0; i < bars; ++i) {
    const int width = (i < 3 ? 3 : 2) - (l == &flint);
    graphics_fill_rect(ctx, GRect(x, l->barsY, width, l->barsH), 0, GCornerNone);
    x += width + (l == &flint ? 1 : 2);
  }
}

static void draw_face(Layer *layer, GContext *ctx) {
  const time_t timestamp = time(NULL);
  const struct tm *now = localtime(&timestamp);
  const Layout *l = layout();
  graphics_context_set_antialiased(ctx, false);
#ifdef PBL_COLOR
  recolor(color(s_settings.case_color), color(s_settings.print_color));
#endif
  graphics_context_set_fill_color(ctx, color(s_settings.case_color));
  graphics_fill_rect(ctx, layer_get_bounds(layer), 0, GCornerNone);
  draw_bezel(ctx, l);

  // The bezel stays fixed. Only move the time when a system overlay covers the LCD.
  const GRect visible = layer_get_unobstructed_bounds(layer);
  const int bottom = visible.origin.y + visible.size.h;
  const bool peek = bottom < l->height - l->frameY;
  int digit_y = l->digitY;
  if (peek) {
    const int top = l->frameY + 2 * l->stroke;
    const int space = bottom - top - l->digitH;
    digit_y = top + (space > 0 ? space / 2 : 0);
#if defined(PBL_PLATFORM_GABBRO)
    // Bias the time slightly lower on Round 2, leaving clearance above the banner.
    if (bottom - digit_y - l->digitH >= 6) {
      digit_y += 3;
    }
#endif
  }
#ifdef PBL_COLOR
  recolor(color(s_settings.digit_color), color(s_settings.lcd_color));
#endif
  graphics_context_set_fill_color(ctx, color(s_settings.digit_color));
  draw_time(ctx, l, now, digit_y, !peek);
  if (peek) {
    return;
  }
  draw_date(ctx, l, now);
  if (!s_settings.hide_battery) {
    draw_battery(ctx, l);
  }
}

static void minute_tick(struct tm *now, TimeUnits changed) {
  layer_mark_dirty(window_get_root_layer(s_window));
}

static void battery_changed(BatteryChargeState charge) {
  layer_mark_dirty(window_get_root_layer(s_window));
}

int main(void) {
  const int bytes = persist_get_size(PREFS_KEY);
  // The first settings record had eight bytes. Appended options default to zero.
  if (bytes >= 8 && bytes <= (int)sizeof(s_settings)) {
    persist_read_data(PREFS_KEY, &s_settings, bytes);
    s_settings.segments = segment_shade(s_settings.segments);
    // Only migrate the old Black & Gold preset. A custom gray LCD stays gray.
    if (s_settings.legacy_badge == 62 && s_settings.case_color == 0 &&
        s_settings.print_color == 62 && s_settings.trim_color == 57 &&
        s_settings.lcd_color == 0 && s_settings.digit_color == 42) {
      s_settings.digit_color = 63;
    }
    s_settings.legacy_badge = 0;
  }
  s_art = gbitmap_create_with_resource(RESOURCE_ID_CLASSICO);
  if (!s_art) {
    return 1;
  }
#ifdef PBL_COLOR
  for (int i = 0; i < 4; i++) {
    s_levels[i] = gbitmap_get_palette(s_art)[i].r;
  }
#endif
  s_window = window_create();
  if (!s_window) {
    gbitmap_destroy(s_art);
    return 1;
  }
  layer_set_update_proc(window_get_root_layer(s_window), draw_face);
  app_message_register_inbox_received(settings_received);
  // Fourteen integer settings can require 155 bytes in one dictionary.
  app_message_open(192, APP_MESSAGE_OUTBOX_SIZE_MINIMUM);
  window_stack_push(s_window, false);
  tick_timer_service_subscribe(MINUTE_UNIT, minute_tick);
  battery_state_service_subscribe(battery_changed);

  app_event_loop();

  app_message_deregister_callbacks();
  battery_state_service_unsubscribe();
  tick_timer_service_unsubscribe();
  window_destroy(s_window);
  gbitmap_destroy(s_art);
  return 0;
}
