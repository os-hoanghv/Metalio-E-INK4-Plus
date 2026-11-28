#include "home_screen/home_screen.h"

#include "display/ui/ui_theme.h"
#include "display/ui/ui_bottom_nav.h"
#include "display/font/fontpack_lvgl.h"
#include "display/font/material_symbols.h"
#include "display/screen/screen_common.h"
#include "display/screen/screen_common_nav.h"
#include "display/screen/vk_key_handler.h"

#include "book_screen/book_screen.h"
#include "settings_screen/settings_screen.h"
#include "book_screen/book_text_util.h"
#include "network_screen/network_screen.h"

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

// Tạo một quick-tile (card nhỏ) có icon + title in đậm + subtitle thường.
// Layout ngang theo design 01-home: icon trái, 2 dòng text phải.
lv_obj_t* QuickTile(lv_obj_t* parent, const char* title, const char* subtitle,
                    lv_event_cb_t cb, const char* icon_ms) {
    lv_obj_t* tile = lv_button_create(parent);
    lv_obj_remove_style_all(tile);
    lv_obj_set_flex_grow(tile, 1);
    // Đủ không gian cho 2 dòng title+subtitle + pad 20×2 = ~82px nội dung.
    lv_obj_set_height(tile, UiSy(80));
    lv_obj_set_style_bg_color(tile, UiTheme::kPaper, 0);
    lv_obj_set_style_bg_opa(tile, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(tile, UiTheme::kInk, 0);
    lv_obj_set_style_border_width(tile, UiTheme::kBorder, 0);
    lv_obj_set_style_radius(tile, UiTheme::kRadius, 0);
    // Padding nội dung đồng nhất 12px (mọi card/tile).
    lv_obj_set_style_pad_hor(tile, UiSx(12), 0);
    lv_obj_set_style_pad_ver(tile, UiSy(12), 0);
    lv_obj_set_style_pad_column(tile, UiSx(12), 0);
    lv_obj_set_style_text_color(tile, UiTheme::kInk, 0);
    lv_obj_set_flex_flow(tile, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(tile, LV_FLEX_ALIGN_START,
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(tile, LV_OBJ_FLAG_SCROLLABLE);
    if (icon_ms) {
        lv_obj_t* ic = lv_label_create(tile);
        lv_label_set_text(ic, icon_ms);
        lv_obj_set_style_text_font(ic, UiTheme::IconFontBig(), 0);
        lv_obj_set_style_text_color(ic, UiTheme::kInk, 0);
    }
    if (title) {
        lv_obj_t* col = lv_obj_create(tile);
        lv_obj_remove_style_all(col);
        lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_grow(col, 1);
        lv_obj_set_width(col, lv_pct(100));
        // BẮT BUỘC set height = CONTENT để col ôm đúng children — nếu không col
        // mặc định fill 100% tile → children bị kick lên top (sát viền trên).
        // Khi col = content, cross-align CENTER của row sẽ center col theo vert.
        lv_obj_set_height(col, LV_SIZE_CONTENT);
        lv_obj_set_style_pad_all(col, 0, 0);
        lv_obj_set_style_pad_row(col, UiSy(2), 0);
        lv_obj_clear_flag(col, LV_OBJ_FLAG_SCROLLABLE);

        lv_obj_t* t = lv_label_create(col);
        lv_label_set_text(t, title);
        // Title bold: Font(15, kSemiBold) = size 26@4bpp Semibold.
        lv_obj_set_style_text_font(t, UiTheme::Font(15, UiTheme::Weight::kSemiBold), 0);
        lv_obj_set_style_text_color(t, UiTheme::kInk, 0);
        lv_obj_set_width(t, lv_pct(100));
        lv_label_set_long_mode(t, LV_LABEL_LONG_DOT);

        if (subtitle && subtitle[0]) {
            lv_obj_t* s = lv_label_create(col);
            lv_label_set_text(s, subtitle);
            lv_obj_set_style_text_font(s, UiTheme::Caption(), 0);
            lv_obj_set_style_text_color(s, UiTheme::kInk, 0);
            lv_obj_set_width(s, lv_pct(100));
            lv_label_set_long_mode(s, LV_LABEL_LONG_DOT);
        }
    }
    if (cb) lv_obj_add_event_cb(tile, cb, LV_EVENT_CLICKED, nullptr);
    return tile;
}

void OpenNetwork(lv_event_t* /*e*/) {
    ScreenCommon_ClearBackStack();
    ScreenLoadReplace(NetworkScreen::Create());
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

    // Content container (KHÔNG scroll — fit into viewport).
    lv_obj_t* body = lv_obj_create(scr);
    lv_obj_remove_style_all(body);
    lv_obj_set_width(body, lv_pct(100));
    lv_obj_set_style_bg_color(body, UiTheme::kPaper, 0);
    lv_obj_set_style_bg_opa(body, LV_OPA_COVER, 0);
    // Padding chặt để fit dashboard vào viewport không scroll.
    lv_obj_set_style_pad_hor(body, UiTheme::kMargin, 0);
    lv_obj_set_style_pad_top(body, UiSy(6), 0);
    lv_obj_set_style_pad_bottom(body, UiSy(6), 0);
    lv_obj_set_style_pad_row(body, UiSy(8), 0);
    lv_obj_set_flex_flow(body, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(body, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_align(body, LV_ALIGN_TOP_MID, 0, status.height);
    // Chiều cao = full trừ status & bottom nav
    lv_obj_set_height(body, LV_VER_RES - status.height - UiBottomNav::Height());
    lv_obj_clear_flag(body, LV_OBJ_FLAG_SCROLLABLE);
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

    // 3) Card "ĐANG ĐỌC DỞ" — theo design 00-home-empty/code.html:
    //   header row: [bookmark] ĐANG ĐỌC DỞ ....... Chưa có sách
    //   center: circle 56px + menu_book 28px / heading 18px bold / body 13px
    //   button: full-width 44px, 2px border, [local_library] Khám phá Thư viện [→]
    std::string latest = reader::book_home_snapshot::LoadLatestAbsPath();
    {
        lv_obj_t* card = UiTheme::Card(body);
        lv_obj_set_width(card, lv_pct(100));
        lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(card, UiSy(8), 0);  // design gap-space-sm
        // Top gap = 10 device (giống card Mục tiêu — user yêu cầu thu lại).
        lv_obj_set_style_pad_top(card, 10, 0);
        // Bottom gọn hơn kCardPad để giảm tổng chiều cao card.
        lv_obj_set_style_pad_bottom(card, UiSy(10), 0);

        // --- Header row ---
        lv_obj_t* head = lv_obj_create(card);
        lv_obj_remove_style_all(head);
        lv_obj_set_width(head, lv_pct(100));
        lv_obj_set_height(head, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(head, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(head, LV_FLEX_ALIGN_SPACE_BETWEEN,
                              LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_all(head, 0, 0);
        lv_obj_clear_flag(head, LV_OBJ_FLAG_SCROLLABLE);

        // Left: bookmark icon (18 design) + "ĐANG ĐỌC DỞ" (label-md semibold uppercase)
        lv_obj_t* head_l = lv_obj_create(head);
        lv_obj_remove_style_all(head_l);
        lv_obj_set_size(head_l, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(head_l, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(head_l, LV_FLEX_ALIGN_START,
                              LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_style_pad_all(head_l, 0, 0);
        lv_obj_set_style_pad_column(head_l, UiSx(4), 0);  // design gap-1
        lv_obj_clear_flag(head_l, LV_OBJ_FLAG_SCROLLABLE);
        {
            lv_obj_t* ic = lv_label_create(head_l);
            lv_label_set_text(ic, MATERIAL_SYMBOL_BOOKMARK);
            lv_obj_set_style_text_font(ic, UiTheme::IconFont(), 0);
            lv_obj_set_style_text_color(ic, UiTheme::kInk, 0);
            lv_obj_set_style_pad_all(ic, 0, 0);
            lv_obj_set_style_margin_all(ic, 0, 0);
            // design text-[18px] → 26 device px (18 * 1.42). Căn visible mid theo
            // tỉ lệ icon 28/text 26 đã duyệt: 13 * 23/26 ≈ 11.
            UiTheme::SetIconScale(ic, 26);
            lv_obj_set_style_translate_y(ic, 11, 0);

            lv_obj_t* lbl = lv_label_create(head_l);
            lv_label_set_text(lbl, "ĐANG ĐỌC DỞ");
            lv_obj_set_style_text_font(lbl, UiTheme::Eyebrow(), 0);
            lv_obj_set_style_text_color(lbl, UiTheme::kInk, 0);
            lv_obj_set_style_text_letter_space(lbl, 1, 0);
            lv_obj_set_style_pad_all(lbl, 0, 0);
            lv_obj_set_style_margin_all(lbl, 0, 0);
        }

        // Right: "Chưa có sách" (label-md medium)
        {
            lv_obj_t* right = lv_label_create(head);
            lv_label_set_text(right, latest.empty() ? "Chưa có sách" : "");
            lv_obj_set_style_text_font(right, UiTheme::Caption(), 0);
            lv_obj_set_style_text_color(right, UiTheme::kInk, 0);
        }

        if (latest.empty()) {
            // --- Center empty-state block (py-2 px-1 gap-1.5) ---
            lv_obj_t* mid = lv_obj_create(card);
            lv_obj_remove_style_all(mid);
            lv_obj_set_width(mid, lv_pct(100));
            lv_obj_set_height(mid, LV_SIZE_CONTENT);
            lv_obj_set_flex_flow(mid, LV_FLEX_FLOW_COLUMN);
            lv_obj_set_flex_align(mid, LV_FLEX_ALIGN_CENTER,
                                  LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
            lv_obj_set_style_pad_top(mid, UiSy(4), 0);      // compact (design py-2)
            lv_obj_set_style_pad_bottom(mid, UiSy(4), 0);
            lv_obj_set_style_pad_left(mid, UiSx(4), 0);     // px-1
            lv_obj_set_style_pad_right(mid, UiSx(4), 0);
            lv_obj_set_style_pad_row(mid, UiSy(4), 0);      // compact (design gap-1.5)
            lv_obj_clear_flag(mid, LV_OBJ_FLAG_SCROLLABLE);

            // Circle 44 design (design 56 quá cao trên 684×1216 → thu cho cân).
            lv_obj_t* circle = lv_obj_create(mid);
            lv_obj_remove_style_all(circle);
            lv_obj_set_size(circle, UiSx(44), UiSx(44));
            lv_obj_set_style_radius(circle, LV_RADIUS_CIRCLE, 0);
            lv_obj_set_style_border_color(circle, UiTheme::kInk, 0);
            lv_obj_set_style_border_width(circle, UiTheme::kBorder, 0);
            lv_obj_set_style_bg_color(circle, UiTheme::kPaper, 0);
            lv_obj_set_style_bg_opa(circle, LV_OPA_COVER, 0);
            lv_obj_set_style_pad_all(circle, 0, 0);
            lv_obj_clear_flag(circle, static_cast<lv_obj_flag_t>(
                LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE));
            {
                lv_obj_t* mi = lv_label_create(circle);
                lv_label_set_text(mi, MATERIAL_SYMBOL_MENU_BOOK);
                lv_obj_set_style_text_font(mi, UiTheme::IconFont(), 0);
                lv_obj_set_style_text_color(mi, UiTheme::kInk, 0);
                UiTheme::SetIconScale(mi, 34);  // design text-[28px] → compact 34
                lv_obj_center(mi);
            }

            // Heading 18px bold → Font(15, SemiBold) = 26 device
            lv_obj_t* h2 = lv_label_create(mid);
            lv_label_set_text(h2, "Chưa có sách đang đọc");
            lv_obj_set_style_text_font(h2, UiTheme::Font(15, UiTheme::Weight::kSemiBold), 0);
            lv_obj_set_style_text_color(h2, UiTheme::kInk, 0);
            lv_obj_set_style_text_align(h2, LV_TEXT_ALIGN_CENTER, 0);
            lv_obj_set_style_pad_top(h2, 0, 0);
            lv_obj_set_width(h2, lv_pct(100));
            lv_label_set_long_mode(h2, LV_LABEL_LONG_WRAP);

            // Body 13px regular, centered
            lv_obj_t* p = lv_label_create(mid);
            lv_label_set_text(p,
                "Chọn một cuốn sách từ Thư viện hoặc truyền sách mới "
                "qua Wi-Fi để bắt đầu đọc.");
            lv_obj_set_style_text_font(p, UiTheme::Caption(), 0);
            lv_obj_set_style_text_color(p, UiTheme::kInk, 0);
            lv_obj_set_style_text_align(p, LV_TEXT_ALIGN_CENTER, 0);
            lv_obj_set_width(p, lv_pct(100));
            lv_label_set_long_mode(p, LV_LABEL_LONG_WRAP);

            // --- Button full-width 44px: [local_library] Khám phá Thư viện [→] ---
            lv_obj_t* btn = lv_button_create(card);
            lv_obj_remove_style_all(btn);
            lv_obj_set_width(btn, lv_pct(100));
            lv_obj_set_height(btn, UiSy(40));  // compact (design h-11 = 44)
            lv_obj_set_style_radius(btn, UiTheme::kRadius, 0);
            lv_obj_set_style_border_color(btn, UiTheme::kInk, 0);
            lv_obj_set_style_border_width(btn, UiTheme::kBorder, 0);
            for (lv_state_t st : {LV_STATE_DEFAULT, LV_STATE_PRESSED,
                                  LV_STATE_FOCUSED, LV_STATE_CHECKED}) {
                lv_obj_set_style_bg_color(btn, UiTheme::kPaper, st);
                lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, st);
            }
            lv_obj_set_style_pad_all(btn, 0, 0);
            lv_obj_set_style_pad_column(btn, UiSx(8), 0);  // gap-space-sm
            lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_ROW);
            lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER,
                                  LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
            lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);
            {
                lv_obj_t* bi = lv_label_create(btn);
                lv_label_set_text(bi, MATERIAL_SYMBOL_LOCAL_LIBRARY);
                lv_obj_set_style_text_font(bi, UiTheme::IconFont(), 0);
                lv_obj_set_style_text_color(bi, UiTheme::kInk, 0);
                lv_obj_set_style_pad_all(bi, 0, 0);
                lv_obj_set_style_margin_all(bi, 0, 0);
                UiTheme::SetIconScale(bi, 28);  // design text-[20px]
                lv_obj_set_style_translate_y(bi, 13, 0);

                lv_obj_t* bl = lv_label_create(btn);
                lv_label_set_text(bl, "Khám phá Thư viện");
                lv_obj_set_style_text_font(bl, UiTheme::Font(15, UiTheme::Weight::kSemiBold), 0);
                lv_obj_set_style_text_color(bl, UiTheme::kInk, 0);
                lv_obj_set_style_pad_all(bl, 0, 0);
                lv_obj_set_style_margin_all(bl, 0, 0);

                lv_obj_t* ai = lv_label_create(btn);
                lv_label_set_text(ai, MATERIAL_SYMBOL_ARROW_FORWARD);
                lv_obj_set_style_text_font(ai, UiTheme::IconFont(), 0);
                lv_obj_set_style_text_color(ai, UiTheme::kInk, 0);
                lv_obj_set_style_pad_all(ai, 0, 0);
                lv_obj_set_style_margin_all(ai, 0, 0);
                UiTheme::SetIconScale(ai, 26);  // design text-[18px]
                lv_obj_set_style_translate_y(ai, 11, 0);
            }
            lv_obj_add_event_cb(btn, OpenLibrary, LV_EVENT_CLICKED, nullptr);
        } else {
            // --- Non-empty: title + progress + nút đọc tiếp ---
            lv_obj_t* title = lv_label_create(card);
            lv_label_set_text(title, BookDisplayTitle(latest).c_str());
            lv_obj_set_style_text_font(title, UiTheme::Heading(), 0);
            lv_obj_set_width(title, lv_pct(100));
            lv_label_set_long_mode(title, LV_LABEL_LONG_WRAP);

            // Progress từ cache thay vì phải mở session.
            int pct_x10 = Book_CachedProgressX10OrZero(latest.c_str());
            int pct = (pct_x10 > 0) ? (pct_x10 / 10) : 0;
            lv_obj_t* pbar = UiTheme::Progress(card, pct);
            lv_obj_set_width(pbar, lv_pct(100));
            lv_obj_t* meta = lv_label_create(card);
            char buf[32];
            snprintf(buf, sizeof(buf), "Đã đọc %d%%", pct);
            lv_label_set_text(meta, buf);
            lv_obj_set_style_text_font(meta, UiTheme::Caption(), 0);
            lv_obj_set_width(meta, lv_pct(100));

            lv_obj_t* btn = UiTheme::InkButton(card, "Đọc tiếp ngay", /*primary=*/false);
            lv_obj_set_width(btn, lv_pct(100));
            lv_obj_add_event_cb(btn, ContinueReading, LV_EVENT_CLICKED, nullptr);
        }
    }

    // 4) Row 2 quick tiles: Thư viện / Truyền Wi-Fi
    {
        lv_obj_t* row = lv_obj_create(body);
        lv_obj_remove_style_all(row);
        lv_obj_set_width(row, lv_pct(100));
        lv_obj_set_height(row, UiSy(80));
        lv_obj_set_style_pad_column(row, UiTheme::kGutter, 0);
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                              LV_FLEX_ALIGN_CENTER);
        lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);
        // Thư viện: subtitle = số sách gần đây (theo design "148 cuốn").
        {
            std::vector<std::string> recent;
            size_t n_recent = reader::book_home_snapshot::LoadRecentAbsPaths(recent);
            char sub[32];
            if (n_recent == 0) {
                snprintf(sub, sizeof(sub), "Chưa có sách");
            } else {
                snprintf(sub, sizeof(sub), "%zu cuốn", n_recent);
            }
            QuickTile(row, "Thư viện", sub, OpenLibrary, MATERIAL_SYMBOL_LOCAL_LIBRARY);
        }
        QuickTile(row, "Truyền Wi-Fi", "Sẵn sàng", OpenNetwork,
                  MATERIAL_SYMBOL_WIFI_TETHERING);
    }

    // 5) Card "ĐỌC GẦN ĐÂY"
    {
        lv_obj_t* card = UiTheme::Card(body);
        lv_obj_set_width(card, lv_pct(100));
        lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(card, UiSy(4), 0);

        lv_obj_t* eyebrow = UiTheme::EyebrowWithIcon(card,
            nullptr, "ĐỌC GẦN ĐÂY");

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

    // 6) Card "Mục tiêu" — design HTML `01-home` cuối:
    //    <section class="... p-space-md ... gap-space-xs">
    //      <div row>icon + "Mục tiêu hôm nay" + "X/45 phút"</div>
    //      <div class="... h-1.5 my-1">progress</div>
    //    </section>
    //
    // Theo yêu cầu user: M_to_top_edge_of_frame == 12 device px CHÍNH XÁC,
    // và gap text-bottom → progress_top == 12 device px (đối xứng trên-dưới).
    // Gap progress_bottom → frame_bottom_edge GIỮ NGUYÊN kCardPad (12 design).
    //
    // Lý do phải dùng translate_y (không chỉ pad_top):
    //   Label widget có dead-leading bên trên glyph M = line_h(37) - base_line(7)
    //   - M_h(19) = 11 device px — LVGL không có API vertical text align để triệt.
    //   visible_M_top = 2(border) + pad_top_card + translate_y(row) + 11(lead)
    //   → pad_top=0, translate_y=-1 → M_top = 12 device px ✓
    //
    // Gap-text-to-progress: row.Bottom = card_inner_top + 37 = 2 + 37 = 39.
    //   M_bottom = M_top + M_h = 12 + 19 = 31 outer.
    //   progress_top = row.Bottom + pad_row = 39 + pad_row.
    //   gap = progress_top - M_bottom = (39 + pad_row) - 31 = 8 + pad_row.
    //   → pad_row = 4 device → gap = 12 device ✓
    {
        lv_obj_t* card = UiTheme::Card(body);
        lv_obj_set_width(card, lv_pct(100));
        lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
        // Gap text → progress bar: 8 device (thu gọn — card đang cao hơn card đầu).
        lv_obj_set_style_pad_row(card, 8, 0);
        // Top: đủ để icon visible_top cách frame_top ~12px (border 2 + pad 10).
        lv_obj_set_style_pad_top(card, 10, 0);
        // Bottom: thu gọn (trước là kCardPad 17 → card quá cao).
        lv_obj_set_style_pad_bottom(card, 12, 0);
        lv_obj_set_style_pad_left(card, UiTheme::kCardPad, 0);
        lv_obj_set_style_pad_right(card, UiTheme::kCardPad, 0);

        // Tính tổng phút hôm nay từ week stats.
        auto ws = reader::book_home_snapshot::LoadWeekStats();
        time_t now = time(nullptr);
        struct tm tmbuf{};
        struct tm* t = localtime_r(&now, &tmbuf);
        int idx = (t && t->tm_wday >= 0 && t->tm_wday <= 6)
            ? ((t->tm_wday + 6) % 7)  // Mon=0 ... Sun=6
            : 0;
        uint32_t today_sec = (ws.valid && idx >= 0 && idx < 7) ? ws.seconds[idx] : 0u;
        const uint32_t kGoalSec = 45u * 60u;
        int goal_pct = (kGoalSec > 0)
            ? static_cast<int>((today_sec * 100u) / kGoalSec) : 0;
        if (goal_pct > 100) goal_pct = 100;

        // 1 dòng duy nhất: icon + title | "X / 45 phút"
        lv_obj_t* row = lv_obj_create(card);
        lv_obj_remove_style_all(row);
        lv_obj_set_width(row, lv_pct(100));
        lv_obj_set_height(row, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        // Cross-axis START (KHÔNG center) để các label dock cùng top của row.
        // Phần dead-leading trên glyph của từng label khác nhau (icon line_h sau
        // scale 24 có glyph chiếm gần hết; text line_h 37 có glyph M ở y=11..30).
        // Center không align visible glyph mà chỉ align container boundary → icon
        // bị lệch trên (do icon glyph gần top line, text glyph M ở giữa line).
        // Giải pháp: START + translate_y trên icon để icon visible_center khớp M
        // visible_center. M visible y = 11..30 (mid 20.5), icon visible y = 0..24
        // (mid 12) → icon cần đẩy xuống +9 để mid = 21 ≈ M mid 20.5 ✓.
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START,
                              LV_FLEX_ALIGN_START);
        lv_obj_set_style_pad_all(row, 0, 0);
        lv_obj_set_style_pad_column(row, UiSx(6), 0);
        lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);

        lv_obj_t* ic = lv_label_create(row);
        lv_label_set_text(ic, MATERIAL_SYMBOL_HOURGLASS_TOP);
        lv_obj_set_style_text_font(ic, UiTheme::IconFont(), 0);
        lv_obj_set_style_text_color(ic, UiTheme::kInk, 0);
        lv_obj_set_style_pad_all(ic, 0, 0);
        lv_obj_set_style_pad_top(ic, 0, 0);
        lv_obj_set_style_pad_bottom(ic, 0, 0);
        lv_obj_set_style_margin_all(ic, 0, 0);
        // Scale icon 30px → 28px design (lớn hơn 24px trước theo user).
        UiTheme::SetIconScale(ic, 28);
        // Align icon visible_center với M glyph visible_center:
        //   Icon glyph 28px sau scale (pivot top-left): y=0..28 → mid 14
        //   M glyph: y=11..30 (mid ~20.5) trong text label line_h 37
        //   → translate_y = 20.5 - 14 ≈ 7
        lv_obj_set_style_translate_y(ic, 13, 0);

        lv_obj_t* name = lv_label_create(row);
        lv_label_set_text(name, "Mục tiêu hôm nay");
        lv_obj_set_style_text_font(name, UiTheme::Font(15, UiTheme::Weight::kSemiBold), 0);
        lv_obj_set_style_text_color(name, UiTheme::kInk, 0);
        lv_obj_set_flex_grow(name, 1);
        // Bütün pad/margin off để glyph khớp layout thuần.
        lv_obj_set_style_pad_all(name, 0, 0);
        lv_obj_set_style_margin_all(name, 0, 0);

        std::string val_str = FormatMinutes(today_sec) + " / 45 phút";
        lv_obj_t* val = lv_label_create(row);
        lv_label_set_text(val, val_str.c_str());
        lv_obj_set_style_text_font(val, UiTheme::Font(15, UiTheme::Weight::kSemiBold), 0);
        lv_obj_set_style_text_color(val, UiTheme::kInk, 0);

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
