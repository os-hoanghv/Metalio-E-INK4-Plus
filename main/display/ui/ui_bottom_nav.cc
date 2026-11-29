#include "display/ui/ui_bottom_nav.h"

#include "display/ui/ui_theme.h"
#include "display/font/font_awesome.h"
#include "display/font/material_symbols.h"
#include "display/screen/screen_common.h"
#include "display/screen/screen_common_nav.h"
#include "display/screen/home_screen/home_screen.h"
#include "display/screen/book_screen/book_screen.h"
#include "display/screen/settings_screen/settings_screen.h"

#include <array>
#include <cstdint>
#include <cstring>

#include "lvgl.h"

namespace UiBottomNav {

namespace {

// Storage chưa có ở M1; tạm thời mount một page "sắp có" — thay bằng StorageScreen ở M2.
lv_obj_t* StorageStubCreate();

struct TabDesc {
    Tab id;
    const char* label_vi;
    const char* label_en;
    const char* icon_ms;     // UTF-8 Material Symbols codepoint từ material_symbols.h
    const lv_image_dsc_t* icon_img; // 1-bit LVGL image (I1), ưu tiên hơn icon_ms
    lv_obj_t* (*factory)();
};

constexpr TabDesc kTabs[] = {
    {Tab::kHome,     "Trang chủ",  "Home",     MATERIAL_SYMBOL_HOME,           nullptr, HomeScreen::Create},
    {Tab::kLibrary,  "Thư viện",  "Library",  MATERIAL_SYMBOL_LOCAL_LIBRARY,  nullptr, BookScreen::Create},
    {Tab::kStorage,  "Bộ nhớ",    "Storage",  MATERIAL_SYMBOL_FOLDER,         nullptr, StorageStubCreate},
    {Tab::kSettings, "Cài đặt",   "Settings", MATERIAL_SYMBOL_SETTINGS,       nullptr, SettingsScreen::Create},
};

lv_obj_t* StorageStubCreate() {
    lv_obj_t* scr = lv_obj_create(nullptr);
    UiTheme::ApplyScreen(scr);
    auto* title = lv_label_create(scr);
    lv_label_set_text(title, "Bộ nhớ\n(sắp có — M2)");
    lv_obj_set_style_text_font(title, UiTheme::Heading(), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, UiSy(120));
    Create(scr, Tab::kStorage);
    ScreenSetIsHome(false);
    return scr;
}

const TabDesc& DescOf(Tab t) {
    for (const auto& d : kTabs) if (d.id == t) return d;
    return kTabs[0];
}

void OnTabClick(lv_event_t* e) {
    auto tab = static_cast<Tab>(reinterpret_cast<uintptr_t>(lv_event_get_user_data(e)));
    if (tab == DescOf(tab).id) {
        // tránh tự nav sang chính tab đang active (vẫn cho chuyển — không sao)
    }
    ScreenCommon_ClearBackStack();
    const TabDesc& d = DescOf(tab);
    lv_obj_t* scr = d.factory ? d.factory() : nullptr;
    if (scr) ScreenLoadReplace(scr);
}

lv_obj_t* MakeTab(lv_obj_t* parent, const TabDesc& d, bool active) {
    lv_obj_t* btn = lv_button_create(parent);
    lv_obj_remove_style_all(btn);
    lv_obj_set_flex_grow(btn, 1);
    lv_obj_set_height(btn, lv_pct(100));
    lv_obj_set_style_radius(btn, 0, 0);
    lv_obj_set_style_border_width(btn, 0, 0);
    // btn pad 0 — wrap sẽ lo padding riêng. Như vậy wrap_top = btn_top và
    // border-top 5px của wrap sẽ hiển thị đúng tại đỉnh nav.
    lv_obj_set_style_pad_all(btn, 0, 0);
    lv_obj_set_style_bg_color(btn, UiTheme::kPaper, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_side(btn, LV_BORDER_SIDE_NONE, 0);
    lv_obj_set_style_border_width(btn, 0, 0);
    // btn row-flex: wrap align TOP ngang (main-axis center ngang do cell rộng).
    // Cross-axis START → wrap_top = btn_top (pad_top=0) → border-top hiển thị.
    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);

    // Wrapper ôm content: width=CONTENT, height=CONTENT. Nội bộ column flex
    // (icon → label) có pad_top(10) để icon cách gạch 5px = 10px tổng. Active
    // border-top 5px chỉ rộng = wrapper width (fit icon+text).
    lv_obj_t* wrap = lv_obj_create(btn);
    lv_obj_remove_style_all(wrap);
    lv_obj_set_width(wrap, LV_SIZE_CONTENT);
    lv_obj_set_height(wrap, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_top(wrap, UiSy(8), 0);
    lv_obj_set_style_pad_bottom(wrap, UiSy(4), 0);  // sát đáy nav hơn
    lv_obj_set_style_pad_left(wrap, 0, 0);
    lv_obj_set_style_pad_right(wrap, 0, 0);
    lv_obj_set_style_bg_opa(wrap, LV_OPA_TRANSP, 0);
    if (active) {
        lv_obj_set_style_border_side(wrap, LV_BORDER_SIDE_TOP, 0);
        lv_obj_set_style_border_color(wrap, UiTheme::kInk, 0);
        lv_obj_set_style_border_width(wrap, 5, 0);
    } else {
        lv_obj_set_style_border_side(wrap, LV_BORDER_SIDE_NONE, 0);
        lv_obj_set_style_border_width(wrap, 0, 0);
    }
    lv_obj_set_flex_flow(wrap, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(wrap, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(wrap, UiSy(4), 0);
    lv_obj_clear_flag(wrap, static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE));

    // Icon: LVGL image (I1, 1-bit) ưu tiên, sau Material Symbols (fontpack 36:1).
    if (d.icon_img != nullptr) {
        lv_obj_t* img = lv_img_create(wrap);
        lv_img_set_src(img, d.icon_img);
        lv_obj_clear_flag(img, static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE));
        lv_obj_set_style_img_recolor(img, UiTheme::kInk, 0);
        lv_obj_set_style_img_recolor_opa(img, LV_OPA_COVER, 0);
    } else if (d.icon_ms != nullptr) {
        lv_obj_t* icon = lv_label_create(wrap);
        lv_label_set_text(icon, d.icon_ms);
        lv_obj_set_style_text_font(icon, UiTheme::IconFontBig(), 0);
        lv_obj_set_style_text_color(icon, UiTheme::kInk, 0);
    }

    lv_obj_t* lbl = lv_label_create(wrap);
    lv_label_set_text(lbl, d.label_vi);
    // Label font lớn hơn Caption (theo user): dùng Label() (26px device).
    lv_obj_set_style_text_font(lbl, UiTheme::Label(), 0);
    lv_obj_set_style_text_color(lbl, UiTheme::kInk, 0);

    lv_obj_add_event_cb(btn, OnTabClick, LV_EVENT_CLICKED,
                        reinterpret_cast<void*>(static_cast<uintptr_t>(d.id)));
    return btn;
}

} // namespace

lv_obj_t* Create(lv_obj_t* parent, Tab active) {
    lv_obj_t* nav = lv_obj_create(parent);
    lv_obj_remove_style_all(nav);
    lv_obj_set_width(nav, lv_pct(100));
    lv_obj_set_height(nav, Height());
    lv_obj_align(nav, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(nav, UiTheme::kPaper, 0);
    lv_obj_set_style_bg_opa(nav, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(nav, 0, 0);
    // Không dùng border-top của nav (theo user — chỉ có gạch của tab active).
    lv_obj_set_flex_flow(nav, LV_FLEX_FLOW_ROW);
    // Cross-axis = END → wrap (icon+text+border) nằm sát đáy nav, không dư dưới.
    lv_obj_set_flex_align(nav, LV_FLEX_ALIGN_SPACE_EVENLY,
                          LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(nav, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(nav, LV_OBJ_FLAG_CLICKABLE);

    for (const auto& d : kTabs) {
        MakeTab(nav, d, d.id == active);
    }
    return nav;
}

} // namespace UiBottomNav
