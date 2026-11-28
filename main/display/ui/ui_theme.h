#pragma once

/**
 * @file ui_theme.h
 * @brief Stitch "E-Ink Paper" design tokens + primitives for Metalio E-Ink4-Plus.
 *
 * Firmware LVGL đang chạy 1-bit (CONFIG_LV_COLOR_DEPTH=1) nên mọi visually-perceived
 * gray/shadow của design gốc được thay bằng: nền trắng + border đen 2px + đảo đen/trắng
 * khi selected. Không dùng shadow / gradient / opa trung gian.
 *
 * Design viewport 390x884; thiết bị 684x1216. Toàn bộ kích thước trong file này dùng
 * UiSx/UiSy (từ ui_scale.h) để scale theo chiều rộng / chiều cao so với ref 480x800.
 */

#include "lvgl.h"

#include "ui_scale.h"

namespace UiTheme {

// ----- Spacing & sizing (design px → firmware qua UiSx/UiSy) -----

constexpr lv_coord_t kBorder   = UiSx(2);   // 1.5px design → 2px (1-bit cần edge dày)
constexpr lv_coord_t kRadius   = UiSx(6);   // 4px design → ~6px
constexpr lv_coord_t kMargin   = UiSx(28);  // 16px design margin ngoài ≥ thumb
constexpr lv_coord_t kGutter   = UiSx(14);  // 8px design gutter
constexpr lv_coord_t kCardPad  = UiSx(12);  // 12px design (→17px device). Mọi nội dung trong khung đều pad này (theo design HTML p-space-md).
constexpr lv_coord_t kTouchMin = UiSx(72);  // 44px design touch target tối thiểu
constexpr lv_coord_t kRowMin   = UiSy(84);  // 48px design row height tối thiểu
constexpr lv_coord_t kNavH     = UiSy(96);  // bottom nav height
constexpr lv_coord_t kProgressH = UiSy(8);  // progress bar dày
constexpr lv_coord_t kDividerH = UiSx(2);  // divider 2px đen

// ----- Font sizes (design 13/15/17/20/24 → firmware 23/26/30/35/42) -----

enum class Weight : uint8_t { kRegular, kSemiBold };

/** Lấy font từ fontpack; weight SemiBold dùng bpp=4, Regular dùng bpp=2.
 *  Trả về nullptr nếu size không có trong fontpack. */
const lv_font_t* Font(int px_design /*13/15/17/20/24*/, Weight w = Weight::kRegular);

/** Shortcut phổ biến: body 30, caption 23, label 26, eyebrow 23, heading 35/42. */
inline const lv_font_t* Body()        { return Font(17); }   // 30px
inline const lv_font_t* Caption()     { return Font(13); }   // 23px
inline const lv_font_t* Label()       { return Font(15); }   // 26px
inline const lv_font_t* Eyebrow()     { return Font(13, Weight::kSemiBold); }
inline const lv_font_t* Heading()     { return Font(20, Weight::kSemiBold); }
inline const lv_font_t* Title()       { return Font(24, Weight::kSemiBold); }

/** Icon font: Material Symbols Outlined @30px 1bpp (61 glyph subset) từ
 *  main/assets/fonts/font.fontpack variant 30:1. Dùng chung với
 *  display/font/material_symbols.h (MATERIAL_SYMBOL_* macros). */
const lv_font_t* IconFont();

/** Icon font lớn hơn (~36px 1bpp) cho bottom nav 96px tall. Variant 36:1. */
const lv_font_t* IconFontBig();

/** Scale Material Symbols label xuống kích thước design (vd 20px từ 30px variant).
 *  LVGL9 transform_scale tham số là Q8 fixed-point: 256 = 100%.
 *  Dùng trong các card nhỏ (Mục tiêu, ...) để line_height icon khớp với text label
 *  và tránh dư khoảng trống trên text do icon line_height (36px) > text line_height (26px).
 */
inline void SetIconScale(lv_obj_t* icon_label, int design_px) {
    // Source Material variant 30px @1bpp. scale = design_px / 30.0 * 256.
    const int kSrcSize = 30;
    int scale = (design_px * 256 + kSrcSize / 2) / kSrcSize;
    if (scale < 32) scale = 32;
    if (scale > 256) scale = 256;
    lv_obj_set_style_transform_scale(icon_label, static_cast<uint32_t>(scale), 0);
    // Pivot top-left để icon baseline không bị trượt xuống khi scale nhỏ.
    lv_obj_set_style_transform_pivot_x(icon_label, 0, 0);
    lv_obj_set_style_transform_pivot_y(icon_label, 0, 0);
}

// ----- Colors (1-bit) -----

constexpr lv_color_t kInk    = LV_COLOR_MAKE(0x00, 0x00, 0x00);
constexpr lv_color_t kPaper  = LV_COLOR_MAKE(0xFF, 0xFF, 0xFF);

// ----- Screen / primitives -----

/** Áp dụng nền paper + text ink + font Body cho toàn screen. Gọi đầu Create(). */
void ApplyScreen(lv_obj_t* scr);

/** Card paper: nền trắng, border đen 2px, radius 6, pad kCardPad. */
lv_obj_t* Card(lv_obj_t* parent);

/** Nút ink: border 2px đen, radius 6, font Label. primary=true → nền đen/chữ trắng. */
lv_obj_t* InkButton(lv_obj_t* parent, const char* text, bool primary);

/** Chip nhỏ (filter/tag): border 2px, radius cao (=pill). selected → đảo. */
lv_obj_t* Chip(lv_obj_t* parent, const char* text, bool selected);

/** Row list-item: height ≥ kRowMin, border-bottom 2px. Trả host, caller thêm nội dung. */
lv_obj_t* ListRow(lv_obj_t* parent);

/** Thanh progress 0..100, dày kProgressH, border 2px, fill đen theo %. */
lv_obj_t* Progress(lv_obj_t* parent, int percent);

/** Đặt trạng thái selected (đảo đen/trắng) cho obj (button/chip). */
void SetSelected(lv_obj_t* obj, bool selected);

/** Divider ngang 2px đen, width = full parent. */
lv_obj_t* HDivider(lv_obj_t* parent);

/** Tạo row eyebrow có icon Material Symbols + text SemiBold cạnh nhau.
 *  Trả về container row để caller không cần quan tâm.
 *  label_font = nullptr (mặc định) → dùng Eyebrow() (13px Semibold). Truyền
 *  font lớn hơn (vd Font(17, kSemiBold)) cho eyebrow kích thước headline. */
lv_obj_t* EyebrowWithIcon(lv_obj_t* parent, const char* icon_ms, const char* text,
                          const lv_font_t* label_font = nullptr);

} // namespace UiTheme
