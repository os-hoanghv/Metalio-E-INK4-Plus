#include "display/ui/ui_theme.h"

#include "display/font/fontpack_lvgl.h"

#include <algorithm>

namespace UiTheme {

namespace {

// Map design size → firmware fontpack size.  Design SUITE: 13/15/17/20/24.
// Firmware fontpack có sẵn sizes: 18,21,23,25,26,28,30,35,36,42 (bpp2),
// 25,30,35,36,42 (bpp4).
int MapSize(int design_px) {
    switch (design_px) {
        case 13: return 23;
        case 15: return 26;
        case 17: return 30;
        case 20: return 35;
        case 24: return 42;
        default: {
            // Fallback: chọn gần nhất trong số sizes khả dụng.
            static const int kAvail[] = {18, 21, 23, 25, 26, 28, 30, 35, 36, 42};
            int best = kAvail[0];
            int best_diff = std::abs(design_px - best);
            for (int s : kAvail) {
                int d = std::abs(design_px - s);
                if (d < best_diff) { best = s; best_diff = d; }
            }
            return best;
        }
    }
}

uint16_t BppForWeight(Weight w) {
    return (w == Weight::kSemiBold) ? 4 : 2;
}

} // namespace

const lv_font_t* Font(int design_px, Weight w) {
    uint16_t bpp = BppForWeight(w);
    // Semibold chỉ có 25/30/35/36/42; nếu mapping ra size khác, fallback về 30 hoặc Regular.
    const lv_font_t* f = fontpack_lv_font_get(static_cast<uint16_t>(MapSize(design_px)), bpp);
    if (f != nullptr) return f;
    // Fallback chain.
    if (w == Weight::kSemiBold) {
        f = fontpack_lv_font_get(30, 4);
        if (f) return f;
        f = fontpack_lv_font_get(35, 4);
        if (f) return f;
    }
    f = fontpack_lv_font_ui(); // default Flash font (30@2 or 25@2)
    return f;
}

const lv_font_t* IconFont() {
    // Material Symbols Outlined variant được pack ở 30@1bpp.
    const lv_font_t* f = fontpack_lv_font_get(30, 1);
    if (f) return f;
    return fontpack_lv_font_ui();
}

const lv_font_t* IconFontBig() {
    // Material Symbols Outlined variant 36@1bpp (cho bottom nav 96px tall).
    const lv_font_t* f = fontpack_lv_font_get(36, 1);
    if (f) return f;
    f = fontpack_lv_font_get(30, 1);
    if (f) return f;
    return fontpack_lv_font_ui();
}

void ApplyScreen(lv_obj_t* scr) {
    lv_obj_set_style_bg_color(scr, kPaper, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(scr, kInk, 0);
    lv_obj_set_style_text_font(scr, Body(), 0);
    lv_obj_set_style_border_color(scr, kPaper, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
}

lv_obj_t* Card(lv_obj_t* parent) {
    lv_obj_t* c = lv_obj_create(parent);
    lv_obj_remove_style_all(c);
    lv_obj_set_style_bg_color(c, kPaper, 0);
    lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(c, kInk, 0);
    lv_obj_set_style_border_width(c, kBorder, 0);
    lv_obj_set_style_border_side(c, LV_BORDER_SIDE_FULL, 0);
    lv_obj_set_style_radius(c, kRadius, 0);
    lv_obj_set_style_pad_all(c, kCardPad, 0);
    lv_obj_set_style_text_color(c, kInk, 0);
    lv_obj_set_style_text_font(c, Body(), 0);
    // Mặc định lv_obj height = LV_PCT(100%); ép về auto để card ôm children
    // (caller thường set width = lv_pct(100); height để content quyết định).
    lv_obj_set_height(c, LV_SIZE_CONTENT);
    lv_obj_clear_flag(c, LV_OBJ_FLAG_SCROLLABLE);
    return c;
}

lv_obj_t* InkButton(lv_obj_t* parent, const char* text, bool primary) {
    lv_obj_t* btn = lv_button_create(parent);
    lv_obj_remove_style_all(btn);
    lv_obj_set_style_radius(btn, kRadius, 0);
    lv_obj_set_style_border_color(btn, kInk, 0);
    lv_obj_set_style_border_width(btn, kBorder, 0);
    lv_obj_set_style_pad_hor(btn, UiSx(24), 0);
    lv_obj_set_style_pad_ver(btn, UiSy(14), 0);
    lv_obj_set_height(btn, std::max<lv_coord_t>(kTouchMin, UiSy(48)));
    // Áp style cho cả LV_STATE_PRESSED/FOCUSED để bg không mất khi tap.
    for (lv_state_t st : {LV_STATE_DEFAULT, LV_STATE_PRESSED, LV_STATE_FOCUSED, LV_STATE_CHECKED}) {
        if (primary) {
            lv_obj_set_style_bg_color(btn, kInk, st);
            lv_obj_set_style_text_color(btn, kPaper, st);
        } else {
            lv_obj_set_style_bg_color(btn, kPaper, st);
            lv_obj_set_style_text_color(btn, kInk, st);
        }
        lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, st);
    }
    lv_obj_set_style_text_font(btn, Label(), 0);
    if (text) {
        lv_obj_t* lbl = lv_label_create(btn);
        lv_label_set_text(lbl, text);
        lv_obj_set_width(lbl, lv_pct(100));
        lv_label_set_long_mode(lbl, LV_LABEL_LONG_WRAP);
        lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_center(lbl);
    }
    return btn;
}

lv_obj_t* Chip(lv_obj_t* parent, const char* text, bool selected) {
    lv_obj_t* chip = lv_button_create(parent);
    lv_obj_remove_style_all(chip);
    lv_obj_set_style_radius(chip, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_color(chip, kInk, 0);
    lv_obj_set_style_border_width(chip, kBorder, 0);
    lv_obj_set_style_pad_hor(chip, UiSx(14), 0);
    lv_obj_set_style_pad_ver(chip, UiSy(6), 0);
    lv_obj_set_height(chip, std::max<lv_coord_t>(kTouchMin / 2, UiSy(30)));
    lv_obj_set_style_text_font(chip, Caption(), 0);
    SetSelected(chip, selected);
    if (text) {
        lv_obj_t* lbl = lv_label_create(chip);
        lv_label_set_text(lbl, text);
        lv_obj_center(lbl);
    }
    return chip;
}

lv_obj_t* ListRow(lv_obj_t* parent) {
    lv_obj_t* row = lv_obj_create(parent);
    lv_obj_remove_style_all(row);
    lv_obj_set_style_bg_color(row, kPaper, 0);
    lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(row, kInk, 0);
    lv_obj_set_style_border_side(row, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_width(row, kBorder, 0);
    lv_obj_set_style_pad_hor(row, kMargin, 0);
    lv_obj_set_style_pad_ver(row, UiSy(14), 0);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, kRowMin);
    lv_obj_set_style_text_color(row, kInk, 0);
    lv_obj_set_style_text_font(row, Body(), 0);
    lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);
    return row;
}

lv_obj_t* Progress(lv_obj_t* parent, int percent) {
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    lv_obj_t* bar = lv_bar_create(parent);
    lv_obj_remove_style_all(bar);
    lv_obj_set_height(bar, kProgressH);
    lv_obj_set_width(bar, lv_pct(100));
    lv_obj_set_style_bg_color(bar, kPaper, 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(bar, kInk, 0);
    lv_obj_set_style_border_width(bar, kBorder, 0);
    lv_obj_set_style_radius(bar, kRadius, 0);
    lv_obj_set_style_pad_all(bar, 0, 0);
    // Indicator (fill phía trong)
    lv_obj_set_style_bg_color(bar, kInk, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(bar, 0, LV_PART_INDICATOR);
    lv_obj_set_style_border_width(bar, 0, LV_PART_INDICATOR);
    lv_bar_set_range(bar, 0, 100);
    lv_bar_set_value(bar, percent, LV_ANIM_OFF);
    return bar;
}

void SetSelected(lv_obj_t* obj, bool selected) {
    if (selected) {
        lv_obj_set_style_bg_color(obj, kInk, 0);
        lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
        lv_obj_set_style_text_color(obj, kPaper, 0);
    } else {
        lv_obj_set_style_bg_color(obj, kPaper, 0);
        lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
        lv_obj_set_style_text_color(obj, kInk, 0);
    }
}

lv_obj_t* HDivider(lv_obj_t* parent) {
    lv_obj_t* d = lv_obj_create(parent);
    lv_obj_remove_style_all(d);
    lv_obj_set_width(d, lv_pct(100));
    lv_obj_set_height(d, kDividerH);
    lv_obj_set_style_bg_color(d, kInk, 0);
    lv_obj_set_style_bg_opa(d, LV_OPA_COVER, 0);
    lv_obj_clear_flag(d, static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE));
    return d;
}

lv_obj_t* EyebrowWithIcon(lv_obj_t* parent, const char* icon_ms, const char* text,
                          const lv_font_t* label_font) {
    lv_obj_t* row = lv_obj_create(parent);
    lv_obj_remove_style_all(row);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    // Cross-axis START (không CENTER) để icon + text dock cùng top row. Align
    // visible glyph bằng translate_y trên icon (CENTER chỉ align container,
    // không align visible glyph vì dead-leading line_h khác nhau).
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START,
                          LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_all(row, 0, 0);
    lv_obj_set_style_pad_column(row, UiSx(6), 0);
    lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);
    if (icon_ms != nullptr) {
        lv_obj_t* ic = lv_label_create(row);
        lv_label_set_text(ic, icon_ms);
        lv_obj_set_style_text_font(ic, IconFont(), 0);
        lv_obj_set_style_text_color(ic, kInk, 0);
        lv_obj_set_style_pad_all(ic, 0, 0);
        lv_obj_set_style_margin_all(ic, 0, 0);
        // Scale icon 30px → 28 design (cùng kích thước icon Mục tiêu theo user).
        // translate_y=13 giống Mục tiêu — vì eyebrow text 23px line_h ~32 có M
        // glyph ~17 mid ~16, icon 28px mid 14 → cần đẩy xuống +13 cho visible
        // center khớp (cap-height lệch trên của eyebrow text được bù bởi dấu
        // tiếng Việt phía trên làm visible top_text cao hơn line midpoint).
        SetIconScale(ic, 28);
        lv_obj_set_style_translate_y(ic, 13, 0);
    }
    lv_obj_t* lbl = lv_label_create(row);
    lv_label_set_text(lbl, text);
    lv_obj_set_style_text_font(lbl, label_font != nullptr ? label_font : Eyebrow(), 0);
    lv_obj_set_style_text_color(lbl, kInk, 0);
    lv_obj_set_flex_grow(lbl, 1);
    lv_obj_set_style_pad_all(lbl, 0, 0);
    lv_obj_set_style_margin_all(lbl, 0, 0);
    lv_label_set_long_mode(lbl, LV_LABEL_LONG_WRAP);
    return row;
}

} // namespace UiTheme
