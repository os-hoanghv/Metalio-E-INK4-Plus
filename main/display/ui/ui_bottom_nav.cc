#include "display/ui/ui_bottom_nav.h"

#include "display/ui/ui_theme.h"
#include "display/font/font_awesome.h"
#include "display/screen/screen_common.h"
#include "display/screen/screen_common_nav.h"
#include "display/screen/home_screen/home_screen.h"
#include "display/screen/book_screen/book_screen.h"
#include "display/screen/settings_screen/settings_screen.h"

#include <array>
#include <cstdint>
#include <cstring>

#include "lvgl.h"

LV_FONT_DECLARE(font_awesome_30_1);

namespace UiBottomNav {

namespace {

// Storage chưa có ở M1; tạm thời mount một page "sắp có" — thay bằng StorageScreen ở M2.
lv_obj_t* StorageStubCreate();

struct TabDesc {
    Tab id;
    const char* label_vi;
    const char* label_en;
    const char* icon_fa;     // UTF-8 FA codepoint từ font_awesome.h
    lv_obj_t* (*factory)();
};

constexpr TabDesc kTabs[] = {
    {Tab::kHome,     "Trang chủ",  "Home",     FONT_AWESOME_HOUSE,          HomeScreen::Create},
    {Tab::kLibrary,  "Thư viện",  "Library",  FONT_AWESOME_PEN_TO_SQUARE,  BookScreen::Create},
    {Tab::kStorage,  "Bộ nhớ",    "Storage",  FONT_AWESOME_SD_CARD,        StorageStubCreate},
    {Tab::kSettings, "Cài đặt",   "Settings", FONT_AWESOME_GEAR,           SettingsScreen::Create},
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
    lv_obj_set_style_pad_all(btn, 0, 0);
    lv_obj_set_style_pad_top(btn, UiSy(10), 0);
    lv_obj_set_style_pad_bottom(btn, UiSy(10), 0);
    if (active) {
        lv_obj_set_style_bg_color(btn, UiTheme::kInk, 0);
        lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    } else {
        lv_obj_set_style_bg_color(btn, UiTheme::kPaper, 0);
        lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    }
    // Border top 2px (chia nav với nội dung) — áp cho cả nhánh active/inactive.
    lv_obj_set_style_border_side(btn, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_border_color(btn, UiTheme::kInk, 0);
    lv_obj_set_style_border_width(btn, UiTheme::kBorder, 0);
    // Column flex: icon ở trên, label dưới, canh giữa ngang & dọc.
    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(btn, UiSy(4), 0);
    lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);

    // Icon FA (font_awesome_30_1, 1bpp 30px hiện trạng color/text_color kế thừa).
    if (d.icon_fa) {
        lv_obj_t* icon = lv_label_create(btn);
        lv_label_set_text(icon, d.icon_fa);
        lv_obj_set_style_text_font(icon, &font_awesome_30_1, 0);
        lv_obj_set_style_text_color(icon, active ? UiTheme::kPaper : UiTheme::kInk, 0);
    }

    lv_obj_t* lbl = lv_label_create(btn);
    // Tạm theo ngôn ngữ: nếu cần distinction theo Lang::Current(), add sau.
    // Hiện tại vi-VN là primary, dùng label_vi.
    lv_label_set_text(lbl, d.label_vi);
    lv_obj_set_style_text_font(lbl, UiTheme::Caption(), 0);
    lv_obj_set_style_text_color(lbl, active ? UiTheme::kPaper : UiTheme::kInk, 0);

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
    lv_obj_set_flex_flow(nav, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(nav, LV_FLEX_ALIGN_SPACE_EVENLY,
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(nav, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(nav, LV_OBJ_FLAG_CLICKABLE);

    for (const auto& d : kTabs) {
        MakeTab(nav, d, d.id == active);
    }
    return nav;
}

} // namespace UiBottomNav
