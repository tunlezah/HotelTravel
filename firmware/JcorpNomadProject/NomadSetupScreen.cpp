// NomadSetupScreen.cpp - see NomadSetupScreen.h. LVGL only.
#include "NomadSetupScreen.h"
#include <string.h>

LV_FONT_DECLARE(nomad_font_big);
LV_FONT_DECLARE(nomad_font_title);
LV_FONT_DECLARE(nomad_font_body);
LV_FONT_DECLARE(nomad_font_small);

// the status pages' colours (NomadStatus.cpp), so the strip sits on them as one design
#define SS_BG     0x071226
#define SS_TEXT   0xeaf6ff
#define SS_MUTED  0x93a9c6
#define SS_RULE   0x1c3157
#define SS_ACCENT 0x4aa3ff

static lv_obj_t *s_root = nullptr;
static int s_shown = 0;

static lv_obj_t *label(lv_obj_t *parent, const lv_font_t *font, uint32_t colour, const char *text, int w) {
  lv_obj_t *l = lv_label_create(parent);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(colour), 0);
  if (w > 0) { lv_obj_set_width(l, w); lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP); }
  lv_label_set_text(l, text ? text : "");
  return l;
}

// one "key  value" pair: the key small and muted, the value under it (wrapped if long)
static void pair(lv_obj_t *col, const char *k, const char *v) {
  if ((!k || !*k) && (!v || !*v)) return;
  if (k && *k) label(col, &nomad_font_small, SS_MUTED, k, 156);
  if (v && *v) label(col, &nomad_font_body, SS_TEXT, v, 156);
}

static lv_obj_t *column(lv_obj_t *parent) {
  lv_obj_t *c = lv_obj_create(parent);
  lv_obj_remove_style_all(c);
  lv_obj_set_width(c, LV_PCT(100));
  lv_obj_set_height(c, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_all(c, 8, 0);
  lv_obj_set_style_pad_row(c, 2, 0);
  return c;
}

void setupScreenHide(void) {
  if (s_root) { lv_obj_del(s_root); s_root = nullptr; }
  s_shown = 0;
}

int setupScreenShown(void) { return s_shown; }

int setupScreenStripTop(void) {
  if (s_shown != 1 || !s_root) return 0;
  lv_obj_update_layout(s_root);   // its height comes from its text: lay it out first
  lv_area_t a;
  lv_obj_get_coords(s_root, &a);
  return a.y1 > 0 ? a.y1 : 1;
}

void setupScreenShow(const SetupScreenMsg *m) {
  setupScreenHide();
  s_root = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(s_root);
  lv_obj_clear_flag(s_root, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_color(s_root, lv_color_hex(SS_BG), 0);
  lv_obj_set_style_bg_opa(s_root, LV_OPA_COVER, 0);
  lv_obj_set_width(s_root, LV_PCT(100));
  if (!m->full) {
    // the strip: bottom of the screen, a rule above it
    lv_obj_set_height(s_root, LV_SIZE_CONTENT);
    lv_obj_align(s_root, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_border_side(s_root, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_border_width(s_root, 1, 0);
    lv_obj_set_style_border_color(s_root, lv_color_hex(SS_RULE), 0);
    lv_obj_t *c = column(s_root);
    pair(c, m->k1, m->v1);
    pair(c, m->k2, m->v2);
    s_shown = 1;
  } else {
    // the code page: everything a phone needs, nothing else
    lv_obj_set_height(s_root, LV_PCT(100));
    lv_obj_t *c = column(s_root);
    lv_obj_set_style_pad_top(c, 14, 0);
    lv_obj_set_style_pad_row(c, 4, 0);
    label(c, &nomad_font_title, SS_ACCENT, m->title, 156);
    label(c, &nomad_font_small, SS_MUTED, "Type this code on your phone", 156);
    // the big font holds digits; when the code is wider than the screen, the title font
    const lv_font_t *f = &nomad_font_big;
    lv_point_t sz;
    lv_txt_get_size(&sz, m->code, f, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    if (sz.x > 156) f = &nomad_font_title;
    lv_obj_t *code = label(c, f, SS_TEXT, m->code, -1);
    lv_obj_set_style_pad_ver(code, 8, 0);
    pair(c, m->k1, m->v1);
    pair(c, m->k2, m->v2);
    if (m->foot[0]) {
      lv_obj_t *ft = label(s_root, &nomad_font_small, SS_MUTED, m->foot, 156);
      lv_obj_align(ft, LV_ALIGN_BOTTOM_MID, 0, -8);
    }
    s_shown = 2;
  }
  lv_obj_move_foreground(s_root);
}
