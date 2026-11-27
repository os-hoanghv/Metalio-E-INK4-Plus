#include "home_screen/home_screen.h"

#include "display/ui/ui_theme.h"
#include "display/ui/ui_bottom_nav.h"
#include "display/font/fontpack_lvgl.h"
#include "display/screen/screen_common.h"
#include "display/screen/screen_common_nav.h"
#include "display/screen/vk_key_handler.h"

#include "book_screen/book_screen.h"
#include "settings_screen/settings_screen.h"
#include "book_screen/book_text_util.h"

#include "reader/book_home_snapshot.h"
#include "reader/book_library.h"

#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>

#include "lvgl.h"

namespace {

constexpr const char* kScreenId = "home";

// File-scope pointer to current home screen (no external consumers after rewrite).
lv_obj_t* g_home_scr = nullptr;

const char* WeekdayVi(int wday) {
    static const char* kNames[] = {"Chủ Nhật", "Thứ Hai", "Thứ Ba", "Thứ Tư",
                                  "Thứ Năm", "Thứ Sáu", "Thứ Bảy"};
    return (wday >= 0 && wday <= 6) ? kNames[wday] : "";
}

const char* MonthVi(int m) {
    static const char* kNames[] = {
        "Tháng 1", "Tháng 2", "Tháng 3", "Tháng 4", "Tháng 5", "Tháng 6",
        "Tháng 7", "Tháng 8", "Tháng 9", "Tháng 10", "Tháng 11", "Tháng 12"};
    return (m >= 1 && m <= 12) ? kNames[m - 1] : "";
}

std::string TodayDateVi() {
    time_t now = time(nullptr);
    struct tm tmbuf{};
    struct tm* t = localtime_r(&now, &tmbuf);
    if (!t) return "";
    char buf[48];
    snprintf(buf, sizeof(buf), "%s, %d %s %d",
             WeekdayVi(t->tm_wday), t->tm_mday, MonthVi(t->tm_mon + 1), t->tm_year + 1900);
    return buf;
}

// Định dạng phút từ giây → "35 phút" / "1 giờ 5 phút"
std::string FormatMinutes(uint32_t seconds) {
    uint32_t total_min = seconds / 60u;
    uint32_t hours = total_min / 60u;
    uint32_t mins = total_min % 60u;
    char buf[32];
    if (hours > 0) {
        snprintf(buf, sizeof(buf), "%lu giờ %lu phút",
                 static_cast<unsigned long>(hours), static_cast<unsigned long>(mins));
    } else {
        snprintf(buf, sizeof(buf), "%lu phút", static_cast<unsigned long>(mins));
    }
    return buf;
}

// Title hiển thị: ưu tiên title từ path; basename nếu rỗng.
std::string BookDisplayTitle(const std::string& abs_path) {
    if (abs_path.empty()) return "";
    std::string t = reader::TitleFromPath(abs_path.c_str());
    if (!t.empty()) return t;
    auto slash = abs_path.find_last_of("/\\");
    return (slash == std::string::npos) ? abs_path : abs_path.substr(slash + 1);
}

void OpenLibrary(lv_event_t* /*e*/) {
    ScreenCommon_ClearBackStack();
    ScreenLoadReplace(BookScreen::Create());
}

void ContinueReading(lv_event_t* /*e*/) {
    ScreenCommon_ClearBackStack();
    ScreenLoadReplace(BookScreen::CreateLatest());
}

bool HomeOnVkKey(const char* key) {
    if (key == nullptr) return false;
    if (std::strcmp(key, "vk_home") == 0) {
        // Đã ở home — không xử lý thêm.
        return true;
    }
    // vk_prev / vk_next tạm chưa gắn dashboard; chuyển về library / settings cho trực quan.
    if (std::strcmp(key, "vk_prev") == 0) {
        ScreenCommon_ClearBackStack();
        ScreenLoadReplace(BookScreen::Create());
        return true;
    }
    if (std::strcmp(key, "vk_next") == 0) {
        ScreenCommon_ClearBackStack();
        ScreenLoadReplace(SettingsScreen::Create());
        return true;
    }
    return false;
}

// Tạo một quick-tile (card nhỏ vuông) có title ở giữa, click → cb.
lv_obj_t* QuickTile(lv_obj_t* parent, const char* label, lv_event_cb_t cb) {
    lv_obj_t* tile = lv_button_create(parent);
    lv_obj_remove_style_all(tile);
    lv_obj_set_flex_grow(tile, 1);
    lv_obj_set_height(tile, UiSy(96));
    lv_obj_set_style_bg_color(tile, UiTheme::kPaper, 0);
    lv_obj_set_style_bg_opa(tile, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(tile, UiTheme::kInk, 0);
    lv_obj_set_style_border_width(tile, UiTheme::kBorder, 0);
    lv_obj_set_style_radius(tile, UiTheme::kRadius, 0);
    lv_obj_set_style_pad_all(tile, UiSx(14), 0);
    lv_obj_set_style_text_color(tile, UiTheme::kInk, 0);
    lv_obj_set_style_text_font(tile, UiTheme::Body(), 0);
    lv_obj_set_flex_flow(tile, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(tile, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    if (label) {
        lv_obj_t* lbl = lv_label_create(tile);
        lv_label_set_text(lbl, label);
        lv_obj_set_style_text_font(lbl, UiTheme::Label(), 0);
    }
    if (cb) lv_obj_add_event_cb(tile, cb, LV_EVENT_CLICKED, nullptr);
    return tile;
}

} // namespace

// ============================================================================
// Public API
// ============================================================================

int HomeScreen::LoadCardStyle() { return kCardStyleBorder; }
void HomeScreen::SaveCardStyle(int /*style*/) { /* không còn notion card style */ }

bool HomeScreen::GoToFirstPage() { return true; }

lv_obj_t* HomeScreen::Create() {
    lv_obj_t* scr = lv_obj_create(nullptr);
    UiTheme::ApplyScreen(scr);
    g_home_scr = scr;

    // Top: vẫn dùng status bar stock (pin / wifi / giờ) — đã 1-bit safe.
    EpdStatusBar status = ScreenCreateStatusBar(scr);

    // Content scroll container
    lv_obj_t* body = lv_obj_create(scr);
    lv_obj_remove_style_all(body);
    lv_obj_set_width(body, lv_pct(100));
    lv_obj_set_style_bg_color(body, UiTheme::kPaper, 0);
    lv_obj_set_style_bg_opa(body, LV_OPA_COVER, 0);
    // Padding chặt hơn top/bottom (UiSy(10)) để fit dashboard vào viewport không scroll.
    lv_obj_set_style_pad_hor(body, UiTheme::kMargin, 0);
    lv_obj_set_style_pad_top(body, UiSy(10), 0);
    lv_obj_set_style_pad_bottom(body, UiSy(10), 0);
    lv_obj_set_style_pad_row(body, UiSy(10), 0);
    lv_obj_set_flex_flow(body, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(body, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_align(body, LV_ALIGN_TOP_MID, 0, status.height);
    // Chiều cao = full trừ status & bottom nav
    lv_obj_set_height(body, LV_VER_RES - status.height - UiBottomNav::Height());
    lv_obj_add_flag(body, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(body, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(body, LV_SCROLLBAR_MODE_OFF);
    lv_obj_clear_flag(body, LV_OBJ_FLAG_CLICK_FOCUSABLE);

    // 1) Header title
    {
        lv_obj_t* title = lv_label_create(body);
        lv_label_set_text(title, "Trang chủ");
        lv_obj_set_style_text_font(title, UiTheme::Title(), 0);
        lv_obj_set_width(title, lv_pct(100));
        lv_label_set_long_mode(title, LV_LABEL_LONG_WRAP);
    }
    // 2) Date line
    {
        std::string d = TodayDateVi();
        lv_obj_t* date = lv_label_create(body);
        lv_label_set_text(date, d.empty() ? "" : d.c_str());
        lv_obj_set_style_text_font(date, UiTheme::Caption(), 0);
        lv_obj_set_width(date, lv_pct(100));
        lv_label_set_long_mode(date, LV_LABEL_LONG_WRAP);
    }

    // 3) Card "ĐANG ĐỌC"
    std::string latest = reader::book_home_snapshot::LoadLatestAbsPath();
    {
        lv_obj_t* card = UiTheme::Card(body);
        lv_obj_set_width(card, lv_pct(100));
        lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(card, UiSy(10), 0);

        lv_obj_t* eyebrow = lv_label_create(card);
        lv_label_set_text(eyebrow, latest.empty() ? "BẮT ĐẦU ĐỌC" : "ĐANG ĐỌC");
        lv_obj_set_style_text_font(eyebrow, UiTheme::Eyebrow(), 0);
        lv_obj_set_width(eyebrow, lv_pct(100));
        lv_label_set_long_mode(eyebrow, LV_LABEL_LONG_WRAP);

        lv_obj_t* title = lv_label_create(card);
        std::string display_title = latest.empty()
            ? std::string("Chọn một cuốn sách\nđể bắt đầu hành trình")
            : BookDisplayTitle(latest);
        lv_label_set_text(title, display_title.c_str());
        lv_obj_set_style_text_font(title, UiTheme::Heading(), 0);
        lv_obj_set_width(title, lv_pct(100));
        lv_label_set_long_mode(title, LV_LABEL_LONG_WRAP);

        if (!latest.empty()) {
            // Progress từ cache thay vì phải mở session.
            int pct_x10 = Book_CachedProgressX10OrZero(latest.c_str());
            int pct = (pct_x10 > 0) ? (pct_x10 / 10) : 0;
            char buf[32];
            snprintf(buf, sizeof(buf), "%d%%", pct);
            lv_obj_t* pbar = UiTheme::Progress(card, pct);
            lv_obj_set_width(pbar, lv_pct(100));
            lv_obj_t* meta = lv_label_create(card);
            snprintf(buf, sizeof(buf), "Đã đọc %d%%", pct);
            lv_label_set_text(meta, buf);
            lv_obj_set_style_text_font(meta, UiTheme::Caption(), 0);
            lv_obj_set_width(meta, lv_pct(100));
        }

        lv_obj_t* btn = UiTheme::InkButton(
            card, latest.empty() ? "Mở thư viện" : "Đọc tiếp ngay", /*primary=*/true);
        lv_obj_set_width(btn, lv_pct(100));
        if (latest.empty()) {
            lv_obj_add_event_cb(btn, OpenLibrary, LV_EVENT_CLICKED, nullptr);
        } else {
            lv_obj_add_event_cb(btn, ContinueReading, LV_EVENT_CLICKED, nullptr);
        }
    }

    // 4) Row 2 quick tiles: Thư viện / Wi-Fi
    {
        lv_obj_t* row = lv_obj_create(body);
        lv_obj_remove_style_all(row);
        lv_obj_set_width(row, lv_pct(100));
        lv_obj_set_height(row, UiSy(96));
        lv_obj_set_style_pad_column(row, UiTheme::kGutter, 0);
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                              LV_FLEX_ALIGN_CENTER);
        lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);
        QuickTile(row, "Thư viện", OpenLibrary);
        QuickTile(row, "Cài đặt", [](lv_event_t* /*e*/) {
            ScreenCommon_ClearBackStack();
            ScreenLoadReplace(SettingsScreen::Create());
        });
    }

    // 5) Card "ĐỌC GẦN ĐÂY"
    {
        lv_obj_t* card = UiTheme::Card(body);
        lv_obj_set_width(card, lv_pct(100));
        lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(card, UiSy(4), 0);

        lv_obj_t* eyebrow = lv_label_create(card);
        lv_label_set_text(eyebrow, "ĐỌC GẦN ĐÂY");
        lv_obj_set_style_text_font(eyebrow, UiTheme::Eyebrow(), 0);
        lv_obj_set_width(eyebrow, lv_pct(100));
        lv_label_set_long_mode(eyebrow, LV_LABEL_LONG_WRAP);

        std::vector<std::string> recent;
        size_t n = reader::book_home_snapshot::LoadRecentAbsPaths(recent);
        if (n == 0 || (n == 1 && !latest.empty() && recent[0] == latest)) {
            lv_obj_t* empty = lv_label_create(card);
            lv_label_set_text(empty, "Chưa có sách gần đây.");
            lv_obj_set_style_text_font(empty, UiTheme::Caption(), 0);
            lv_obj_set_width(empty, lv_pct(100));
            lv_label_set_long_mode(empty, LV_LABEL_LONG_WRAP);
        } else {
            int shown = 0;
            for (const auto& p : recent) {
                if (shown >= 2) break;
                lv_obj_t* r = UiTheme::ListRow(card);
                lv_obj_set_width(r, lv_pct(100));
                lv_obj_set_style_pad_hor(r, 0, 0);
                lv_obj_set_style_border_side(r, LV_BORDER_SIDE_NONE, 0);
                lv_obj_set_height(r, LV_SIZE_CONTENT);
                lv_obj_set_style_pad_ver(r, UiSy(8), 0);
                lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
                lv_obj_set_flex_align(r, LV_FLEX_ALIGN_SPACE_BETWEEN,
                                      LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
                lv_obj_clear_flag(r, LV_OBJ_FLAG_SCROLLABLE);

                std::string title_text = BookDisplayTitle(p);
                lv_obj_t* t = lv_label_create(r);
                lv_label_set_text(t, title_text.c_str());
                lv_obj_set_style_text_font(t, UiTheme::Label(), 0);
                lv_obj_set_flex_grow(t, 1);
                lv_label_set_long_mode(t, LV_LABEL_LONG_DOT);

                int pct_x10 = Book_CachedProgressX10OrZero(p.c_str());
                int pct = (pct_x10 > 0) ? (pct_x10 / 10) : 0;
                char buf[16];
                snprintf(buf, sizeof(buf), "%d%%", pct);
                lv_obj_t* pct_lbl = lv_label_create(r);
                lv_label_set_text(pct_lbl, buf);
                lv_obj_set_style_text_font(pct_lbl, UiTheme::Caption(), 0);

                ++shown;
            }
            lv_obj_t* seeall = UiTheme::InkButton(card, "Xem toàn bộ", /*primary=*/false);
            lv_obj_set_width(seeall, lv_pct(100));
            lv_obj_add_event_cb(seeall, OpenLibrary, LV_EVENT_CLICKED, nullptr);
        }
    }

    // 6) Card "MỤC TIÊU HÔM NAY"
    {
        lv_obj_t* card = UiTheme::Card(body);
        lv_obj_set_width(card, lv_pct(100));
        lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(card, UiSy(8), 0);

        lv_obj_t* eyebrow = lv_label_create(card);
        lv_label_set_text(eyebrow, "MỤC TIÊU HÔM NAY");
        lv_obj_set_style_text_font(eyebrow, UiTheme::Eyebrow(), 0);
        lv_obj_set_width(eyebrow, lv_pct(100));
        lv_label_set_long_mode(eyebrow, LV_LABEL_LONG_WRAP);

        // Tính tổng phút hôm nay từ week stats.
        auto ws = reader::book_home_snapshot::LoadWeekStats();
        time_t now = time(nullptr);
        struct tm tmbuf{};
        struct tm* t = localtime_r(&now, &tmbuf);
        // Số tuần: chủ nhật = 0; week stats lưu Monday..Sunday theo index 0..6.
        int idx = (t && t->tm_wday >= 0 && t->tm_wday <= 6)
            ? ((t->tm_wday + 6) % 7)  // Mon=0 ... Sun=6
            : 0;
        uint32_t today_sec = (ws.valid && idx >= 0 && idx < 7) ? ws.seconds[idx] : 0u;
        // Mục tiêu mặc định 45 phút (có thể tùy biến qua NVS sau).
        const uint32_t kGoalSec = 45u * 60u;
        int goal_pct = (kGoalSec > 0)
            ? static_cast<int>((today_sec * 100u) / kGoalSec) : 0;
        if (goal_pct > 100) goal_pct = 100;

        lv_obj_t* row = lv_obj_create(card);
        lv_obj_remove_style_all(row);
        lv_obj_set_width(row, lv_pct(100));
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN,
                              LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_t* done = lv_label_create(row);
        lv_label_set_text(done, FormatMinutes(today_sec).c_str());
        lv_obj_set_style_text_font(done, UiTheme::Heading(), 0);
        lv_obj_t* goal = lv_label_create(row);
        lv_label_set_text(goal, "/ 45 phút");
        lv_obj_set_style_text_font(goal, UiTheme::Caption(), 0);

        lv_obj_t* pbar = UiTheme::Progress(card, goal_pct);
        lv_obj_set_width(pbar, lv_pct(100));
    }

    // 7) Bottom nav
    UiBottomNav::Create(scr, UiBottomNav::Tab::kHome);

    // Hardware keys
    VkKey_AttachScreen(scr, kScreenId,
                       VkKeyScreenDesc{HomeScreen::Create, HomeOnVkKey,
                                       nullptr, nullptr, nullptr, nullptr,
                                       nullptr, nullptr});

    ScreenSetIsHome(true);
    return scr;
}
