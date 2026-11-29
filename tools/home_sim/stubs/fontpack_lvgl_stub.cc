// fontpack_lvgl_stub.cc — thay cho main/display/font/fontpack_lvgl.cc (ESP-only).
// Dùng LVGL TinyTTF để load font có dấu tiếng Việt + Material Symbols Outlined
// (cùng font gốc Google như firmware thật).
//
// Để layout khớp 1:1 với thiết bị, **override line_height & base_line** của
// font TTF về giá trị thật trong main/assets/fonts/font.fontpack (đã parse
// bằng tools/fontpack/build_fontpack.py). Code home_screen.cc phụ thuộc metrics
// này để tính translate_y của icon — nếu TTF dùng line_height tự tính (lớn
// hơn do ascender Material Symbols Outlined sâu) thì icon sẽ lệch.
//
// Bảng metric thật (từ font.fontpack, đo được max(top) - min(bottom)):
//   (size,bpp) -> (line_h, base)
//   25@2/4  : (35, 7)
//   26@2/4  : (36, 7)
//   28@2/4  : (39, 8)
//   30@1    : (33, 3)   ← Material Symbols icon
//   30@2/4  : (43, 9)
//   35@2/4  : (49, 10)
//   36@1    : (39, 3)   ← Material Symbols big (bottom nav)
//   36@2/4  : (51, 10)
//   42@2/4  : (59, 12)
#include "display/font/fontpack_lvgl.h"
#include "lvgl.h"

#include <cstdint>
#include <cstdio>

namespace {
const char* kArialRegular    = "A:assets/Arial.ttf";
const char* kArialBold       = "A:assets/Arial-Bold.ttf";
const char* kMaterialSymbols = "A:assets/MaterialSymbolsOutlined.ttf";

constexpr size_t kCacheCap = 24;
struct FontSlot {
    uint16_t size = 0;
    uint16_t bpp = 0;
    lv_font_t* font = nullptr;
};
FontSlot g_cache[kCacheCap];

// Bảng (size,bpp) -> (line_height, base_line) được tính bằng đúng công thức
// EstimateMetrics trong main/display/font/fontpack_lvgl.cc:
//   line_h = max_ascent - max_descent + 2
//   base   = -max_descent + 1
// với probes = [H g 你 国 A y Ấ Ố Ụ ừ]. Material Symbols fontpack 30@1/36@1
// tình cờ có chứa H/g/A/y nên probes match cho ra kết quả nhỏ (24/29), KHÔNG
// phải 33/39 như mình đo bằng max(top)-min(bot) toàn glyph.
//
// Script: tools/home_sim/scripts/calc_metrics.py (chạy 1 lần khi fontpack đổi).
struct Metrics { int line_h; int base; };
bool LookupMetrics(uint16_t size, uint16_t bpp, Metrics& out) {
    (void)bpp;  // bpp 2 và 4 có cùng metrics; chỉ 30/36@1 khác fontpack thật.
    switch (size) {
        case 18: out = {26, 5}; return true;
        case 21: out = {31, 6}; return true;
        case 23: out = {33, 6}; return true;
        case 25: out = {36, 7}; return true;
        case 26: out = {37, 7}; return true;
        case 28: out = {40, 8}; return true;
        case 30: out = (bpp == 1) ? Metrics{24, 1} : Metrics{43, 8}; return true;
        case 35: out = {49, 9}; return true;
        case 36: out = (bpp == 1) ? Metrics{29, 2} : Metrics{51, 9}; return true;
        case 42: out = {59, 11}; return true;
        default:
            // Ước lượng tỷ lệ theo 30@4.
            out = {static_cast<int>(size * 43 / 30), static_cast<int>(size * 8 / 30)};
            return true;
    }
}

lv_font_t* FindCache(uint16_t size, uint16_t bpp) {
    for (auto& s : g_cache) {
        if (s.font && s.size == size && s.bpp == bpp) return s.font;
    }
    return nullptr;
}

lv_font_t* CreateTtf(uint16_t size, uint16_t bpp) {
    const char* path;
    if (bpp == 1) {
        path = kMaterialSymbols;
    } else {
        // Body text mặc định SemiBold preview cho rõ.
        path = kArialBold;
    }
    // Tạo TTF ở size của fontpack thật (30 cho icon, hoặc size thực cho text).
    // SetIconScale sẽ scale 30px → design size qua transform_scale như device.
    lv_font_t* f = lv_tiny_ttf_create_file(path, static_cast<int32_t>(size));
    if (!f) {
        fprintf(stderr, "[fontpack_stub] TTF create failed path=%s size=%u\n", path, size);
        return nullptr;
    }
    // OVERRIDE line_height & base_line về giá trị fontpack thật để layout khớp device.
    Metrics m;
    if (LookupMetrics(size, bpp, m)) {
        f->line_height = m.line_h;
        f->base_line   = m.base;
    }
    return f;
}
}  // namespace

extern "C" {

const lv_font_t* fontpack_lv_font_get(uint16_t size, uint16_t bpp) {
    if (auto* cached = FindCache(size, bpp)) return cached;
    lv_font_t* f = CreateTtf(size, bpp);
    if (!f) return nullptr;
    for (auto& s : g_cache) {
        if (!s.font) { s = {size, bpp, f}; return f; }
    }
    lv_tiny_ttf_destroy(g_cache[0].font);
    g_cache[0] = {size, bpp, f};
    return f;
}

const lv_font_t* fontpack_lv_font_sd(uint16_t size, uint16_t bpp) {
    return fontpack_lv_font_get(size, bpp);
}

const lv_font_t* fontpack_lv_font_ui(void) {
    return fontpack_lv_font_get(20, 4);  // body text 20 design → MapSize 35
}

uint16_t fontpack_lv_font_bpp(const lv_font_t* /*font*/) { return 4; }
bool fontpack_lv_ensure_ready(void) { return true; }

}  // extern "C"
