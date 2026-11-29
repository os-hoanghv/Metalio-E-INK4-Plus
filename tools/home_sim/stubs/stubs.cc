// stubs.cc — Tập hợp các symbol ESP-only được home_screen.cc + dependencies
// tham chiếu. Mọi hàm trả giá trị an toàn / no-op; mục tiêu là link được trên
// PC SDL simulator.
//
// Header thật được include (header-only an toàn), chỉ thân hàm được tự định nghĩa.

// Windows MinGW không có localtime_r; cung cấp shim dùng localtime_s.
#include <ctime>
inline struct tm* localtime_r_shim(const time_t* t, struct tm* out) {
    if (localtime_s(out, t) != 0) return nullptr;
    return out;
}
#define localtime_r localtime_r_shim

#include "lvgl.h"

#include <cstring>
#include <string>
#include <vector>

#include "display/screen/screen_common.h"
#include "display/screen/screen_common_nav.h"
#include "display/screen/vk_key_handler.h"
#include "display/screen/home_screen/home_screen.h"
#include "display/screen/book_screen/book_screen.h"
#include "display/screen/book_screen/book_text_util.h"
#include "display/screen/settings_screen/settings_screen.h"
#include "display/screen/network_screen/network_screen.h"
#include "display/ui/ui_theme.h"
#include "display/font/material_symbols.h"
#include "reader/book_home_snapshot.h"
#include "reader/book_library.h"
#include "reader/book_progress_cache.h"

// ============================================================================
// screen_common.h
// ============================================================================
lv_coord_t ScreenStatusBarHeight() { return 0; }
EpdStatusBar ScreenCreateStatusBar(lv_obj_t* /*scr*/) { return EpdStatusBar{}; }
lv_obj_t* ScreenCreateToast(lv_obj_t* parent, const char* /*text*/) { return parent; }
void ScreenShowToast(const char* /*text*/) {}

// Stub ScreenLoadReplace: thực sự load màn mới + delete màn cũ, để simulate
// điều hướng khi tap vào các card/quick tile trong HomeScreen.
lv_obj_t* g_sim_active_scr = nullptr;
static void SimReturnHome(lv_event_t* /*e*/) {
    ScreenLoadReplace(HomeScreen::Create());
}
void ScreenLoadReplace(lv_obj_t* new_scr) {
    fprintf(stderr, "[Sim] ScreenLoadReplace called new_scr=%p g_sim_active=%p\n",
            (void*)new_scr, (void*)g_sim_active_scr);
    if (!new_scr) { fprintf(stderr, "[Sim]   -> new_scr NULL, ignore\n"); return; }
    lv_obj_t* old = g_sim_active_scr;
    lv_screen_load(new_scr);
    g_sim_active_scr = new_scr;
    if (old && old != new_scr) lv_obj_delete_async(old);
}
void ScreenNavigateTo(lv_obj_t* (* /*create*/)(), lv_obj_t* (* /*return_to*/)()) {}
void ScreenNavigateBack() {}
void ScreenSetIsHome(bool /*is_home*/) {}
bool ScreenIsHome() { return false; }
void ScreenGoHome() {}
void ScreenRequestHome() {}
void ScreenRequestBack() {}

// ============================================================================
// screen_common_nav.h
// ============================================================================
void ScreenCommon_ClearBackStack() {}
void ScreenCommon_PushBackFactory(ScreenFactory /*factory*/) {}
ScreenFactory ScreenCommon_PopBackFactory() { return nullptr; }
void ScreenCommon_GoHomeAsync(void* /*user_data*/) {}
void ScreenCommon_NavigateBackAsync(void* /*user_data*/) {}
void ScreenCommon_CancelPendingNavigation() {}

// ============================================================================
// vk_key_handler.h
// ============================================================================
void VkKey_OnScreenLifecycle(const char* /*name*/, vk_screen_lifecycle_t /*event*/) {}
const char* VkKey_ActiveScreen() { return "home"; }
ScreenFactory VkKey_GetScreenFactory(const char* /*name*/) { return nullptr; }
void VkKey_SetScreenFactory(const char* /*name*/, ScreenFactory /*factory*/) {}
BootKeyAction VkKey_GetBootClick(const char* /*name*/) { return nullptr; }
BootKeyAction VkKey_GetBootLongPress(const char* /*name*/) { return nullptr; }
void VkKey_AttachScreen(lv_obj_t* /*scr*/, const char* /*name*/,
                        const VkKeyScreenDesc& /*desc*/) {}

// ============================================================================
// Screen factories — trả dummy screen có nội dung text để user verify click
// vào các quick tile của HomeScreen trong simulator.
// ============================================================================
static lv_obj_t* SimStubScreen(const char* title, const char* subtitle,
                                const char* icon_ms) {
    lv_obj_t* scr = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(scr, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 30, 0);
    lv_obj_set_flex_flow(scr, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(scr, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    if (icon_ms) {
        lv_obj_t* ic = lv_label_create(scr);
        lv_label_set_text(ic, icon_ms);
        lv_obj_set_style_text_font(ic, UiTheme::IconFontBig(), 0);
        lv_obj_set_style_text_color(ic, lv_color_black(), 0);
    }
    lv_obj_t* t = lv_label_create(scr);
    lv_label_set_text(t, title);
    lv_obj_set_style_text_font(t, LV_FONT_DEFAULT, 0);
    lv_obj_set_style_text_color(t, lv_color_black(), 0);
    lv_obj_set_style_text_align(t, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_t* s = lv_label_create(scr);
    lv_label_set_text(s, subtitle);
    lv_obj_set_style_text_color(s, lv_color_black(), 0);
    lv_obj_set_style_text_align(s, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_top(s, 16, 0);

    lv_obj_t* hint = lv_label_create(scr);
    lv_label_set_text(hint, "(Sim stub — bấm để về Trang chủ)");
    lv_obj_set_style_text_color(hint, lv_color_make(0x80,0x80,0x80), 0);
    lv_obj_set_style_pad_top(hint, 30, 0);

    lv_obj_t* back = lv_button_create(scr);
    lv_obj_remove_style_all(back);
    lv_obj_set_style_radius(back, 6, 0);
    lv_obj_set_style_border_width(back, 2, 0);
    lv_obj_set_style_border_color(back, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(back, LV_OPA_TRANSP, 0);
    lv_obj_set_style_pad_hor(back, 24, 0);
    lv_obj_set_style_pad_ver(back, 12, 0);
    lv_obj_t* bl = lv_label_create(back);
    lv_label_set_text(bl, "<-- Ve trang chu");
    lv_obj_set_style_text_color(bl, lv_color_black(), 0);
    lv_obj_set_style_text_font(bl, LV_FONT_DEFAULT, 0);
    lv_obj_add_event_cb(back, SimReturnHome, LV_EVENT_CLICKED, nullptr);
    return scr;
}

lv_obj_t* BookScreen::Create() {
    return SimStubScreen("Thư viện",
                          "Đây là màn BookScreen (sim stub).",
                          MATERIAL_SYMBOL_LOCAL_LIBRARY);
}
lv_obj_t* BookScreen::CreateLatest() { return BookScreen::Create(); }
bool BookScreen::LoadBootResume() { return false; }
lv_obj_t* BookScreen::CreateBootResume() { return BookScreen::Create(); }
bool BookScreen::PreparePowerOff() { return true; }
bool BookScreen::IsReadingActive() { return false; }
bool BookScreen::IsReadScreenActive() { return false; }

lv_obj_t* SettingsScreen::Create() {
    return SimStubScreen("Cài đặt",
                          "Đây là màn SettingsScreen (sim stub).",
                          MATERIAL_SYMBOL_SETTINGS);
}
lv_obj_t* SettingsScreen::CreateNetwork() { return SettingsScreen::Create(); }
lv_obj_t* SettingsScreen::CreatePager() { return SettingsScreen::Create(); }
lv_obj_t* SettingsScreen::CreateBluetooth() { return SettingsScreen::Create(); }
lv_obj_t* SettingsScreen::CreateTest() { return SettingsScreen::Create(); }
void SettingsScreen::ReloadAfterLanguageChange() {}
void SettingsScreen_OnEnterStandby() {}
void SettingsScreen_OnResumeFromStandby() {}

lv_obj_t* NetworkScreen::Create() {
    return SimStubScreen("Truyền Wi-Fi",
                          "Đây là màn NetworkScreen (sim stub).",
                          MATERIAL_SYMBOL_WIFI);
}
void NetworkScreen::BuildTransfer(lv_obj_t* /*parent*/) {}
void NetworkScreen::CloseTransfer() {}
bool NetworkScreen::OnVkKey(const char* /*key_name*/) { return false; }

// ============================================================================
// book_text_util.h
// ============================================================================
lv_coord_t Book_ContentWidth() { return 0; }
lv_coord_t Book_MeasureTextWidth(const lv_font_t* /*font*/, const char* /*text*/) { return 0; }
std::string TruncateTextToWidth(const std::string& text, const lv_font_t* /*font*/,
                                 lv_coord_t /*max_w*/) { return text; }
std::string TruncateFilenameKeepExt(const std::string& name, const lv_font_t* /*font*/,
                                     lv_coord_t /*max_w*/) { return name; }
void Book_DisableScroll(lv_obj_t* /*obj*/) {}
lv_obj_t* Book_AddColRule(lv_obj_t* /*row*/) { return nullptr; }
void Book_FinishColRule(lv_obj_t* /*row*/, lv_obj_t* /*host*/) {}
void Book_ShowMessage(lv_obj_t* /*parent*/, const char* /*msg*/,
                      const lv_font_t* /*font*/) {}
int Book_ListPageCount() { return 0; }
void Book_ClampListPage() {}
int Book_CachedProgressX10OrZero(const char* /*book_abs_path*/) { return 0; }
lv_obj_t* Book_CreateProgressPctBadge(lv_obj_t* parent, int /*pct_x10*/) {
    return lv_label_create(parent);
}
void Book_SetFilenameMiddle(lv_obj_t* /*label*/, const char* /*filename*/) {}

// ============================================================================
// reader/book_home_snapshot.h
// ============================================================================
namespace reader { namespace book_home_snapshot {
std::string LoadLatestAbsPath() { return ""; }
size_t LoadRecentAbsPaths(std::vector<std::string>& out) { out.clear(); return 0; }
WeekStats LoadWeekStats() { return WeekStats{}; }
AggregateStats LoadAggregateStats() { return AggregateStats{}; }
void HydrateFromNvs() {}
void NoteOpenedBook(const char* /*book_abs_path*/) {}
void RemoveBook(const char* /*book_abs_path*/) {}
void SubtractAggregateContribution(uint32_t /*reading_seconds*/, bool /*finished*/) {}
void UpdateAggregateProgress(uint32_t /*old_seconds*/, bool /*old_finished*/,
                              uint32_t /*seconds*/, bool /*finished*/) {}
void AddDailyReadingSeconds(uint32_t /*date*/, uint32_t /*seconds*/) {}
}}

// ============================================================================
// reader/book_library.h
// ============================================================================
namespace reader {
void InvalidateBookLibraryCache() {}
uint32_t BookLibraryRevision() { return 0; }
BookFormat DetectFormatByPath(const char* /*path*/) { return BookFormat::kUnknown; }
std::string TitleFromPath(const char* path) {
    if (!path) return "";
    std::string s(path);
    auto slash = s.find_last_of("/\\");
    return (slash == std::string::npos) ? s : s.substr(slash + 1);
}
}

// ============================================================================
// reader/book_progress_cache.h
// ============================================================================
namespace reader { namespace book_progress_cache {
bool TryGet(const char* /*book_abs_path*/, BookSession::ProgressPeek& out) {
    out = BookSession::ProgressPeek{};
    return false;
}
void Upsert(const char* /*book_abs_path*/, const BookSession::ProgressPeek& /*peek*/) {}
void Erase(const char* /*book_abs_path*/) {}
}}
