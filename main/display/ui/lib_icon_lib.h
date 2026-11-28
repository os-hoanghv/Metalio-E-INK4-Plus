// Icon tab "Thư viện" (bottom nav), dùng trong ui_bottom_nav.cc.
//
// Dạng: 4 gáy sách (cao / thấp / vừa / nghiêng) + nét chân ngang — "Iil".
// Raster 36×36 I1 (1-bit indexed) từ SVG 24×24 (scale 1.5×, stroke 3px).
//
// Quan trọng (LVGL9, LV_COLOR_FORMAT_I1):
//   Buffer `data` BẮT BUỘC bắt đầu bằng 8-byte palette (2 entry × RGBA8888):
//     palette[0] = bit=0 → background (trong suốt, alpha=0)
//     palette[1] = bit=1 → ink stroke (đen đặc, alpha=255)
//   Bitmap hiện tại được tác giả với bit=1 = nét (ink), bit=0 = background
//   → palette phải đảo ngược so với app_store_icons.cc (đó là bit=0=ink).
//   Sau palette là 180 byte bitmap (stride=5, 5×36=180).
//   Tổng data_size = 8 + 180 = 188. Bỏ sót palette sẽ làm LVGL rendering
//   toàn pixel trong suốt (đó là bug của phiên bản trước).
//
// Tham chiếu chuẩn LVGL9 I1: main/app_store/app_store_icons.cc:5-6 và
// main/app_store/app_icon_resource.cc:17-19 đều khai báo 8-byte palette
// ở đầu buffer cho LV_COLOR_FORMAT_I1.
#pragma once

#include "lvgl.h"

static const uint8_t lib_icon_lib_map[188] = {
    // palette[0] = transparent (bit=0 = background): R=255 G=255 B=255 A=0
    255, 255, 255, 0,
    // palette[1] = opaque ink (bit=1 = stroke): R=0 G=0 B=0 A=255
    0, 0, 0, 255,
    // bitmap (36 rows × 5 bytes = 180 bytes)
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 128, 0, 0, 0, 3, 192, 0, 0, 0, 3, 192, 24, 0, 0, 3, 192, 61, 192, 0, 3, 198, 61, 192, 0, 3, 207, 61, 192, 0, 3, 207, 60, 224, 0, 3, 207, 60, 224, 0, 3, 207, 60, 224, 0, 3, 207, 60, 112, 0, 3, 207, 60, 112, 0, 3, 207, 60, 112, 0, 3, 207, 60, 56, 0, 3, 207, 60, 56, 0, 3, 207, 60, 56, 0, 3, 207, 60, 28, 0, 3, 207, 60, 28, 0, 3, 207, 60, 28, 0, 3, 207, 60, 14, 0, 3, 207, 60, 14, 0, 3, 207, 60, 14, 0, 3, 207, 60, 7, 0, 3, 207, 60, 7, 0, 63, 255, 255, 255, 192, 63, 255, 255, 255, 192, 3, 207, 60, 3, 128, 1, 134, 24, 3, 128, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

const lv_image_dsc_t lib_icon_lib_img = {
    .header = {
        .magic = LV_IMAGE_HEADER_MAGIC,
        .cf = LV_COLOR_FORMAT_I1,
        .flags = 0,
        .w = 36,
        .h = 36,
        .stride = 5,
    },
    .data_size = 188,
    .data = lib_icon_lib_map,
};
