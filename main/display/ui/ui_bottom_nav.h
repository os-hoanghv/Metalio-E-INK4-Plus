#pragma once

/**
 * @file ui_bottom_nav.h
 * @brief Thanh điều hướng dưới 4 tab theo design Stitch:
 *        Trang chủ / Thư viện / Bộ nhớ / Cài đặt.
 *
 * Quy ước tab-switch: clear back stack rồi ScreenLoadReplace sang factory.
 * Không dùng ScreenNavigateTo (sẽ push back stack, không hợp cho tab root).
 */

#include "lvgl.h"

#include "ui_scale.h"

namespace UiBottomNav {

enum class Tab : uint8_t {
    kHome = 0,
    kLibrary = 1,
    kStorage = 2,
    kSettings = 3,
};

/** Tạo thanh nav gắn dưới screen. height = UiTheme::kNavH. Trả container.
 *  @param active tab đang được chọn (đảo màu). */
lv_obj_t* Create(lv_obj_t* parent, Tab active);

/** Kích thước chiều cao (cho caller reserve khoảng trống nội dung). */
constexpr lv_coord_t Height() { return UiSy(96); }

} // namespace UiBottomNav
