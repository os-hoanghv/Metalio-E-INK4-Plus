# Home Screen Simulator (PC preview)

Cửa sổ SDL 684×1216 render chính xác `HomeScreen::Create()` từ firmware, dùng LVGL thật (cùng `managed_components/lvgl__lvgl` v9.5.0). Mọi thay đổi code trong `home_screen.cc`/`ui_theme.cc`/`ui_bottom_nav.cc` rebuild ~5s rồi preview ngay — không cần flash thiết bị.

## Cài đặt (chỉ 1 lần)

Đã cài sẵn trên máy này:
- MinGW-w64 (GCC 14.2): `C:\Users\Huang\tools\mingw64`
- SDL2 dev (2.30.10 MinGW): `C:\Users\Huang\tools\SDL2`
- cmake / ninja: IDF bundled

## Build + chạy

```bat
tools\home_sim\run.bat            REM incremental build + run
tools\home_sim\run.bat rebuild     REM clean rebuild + run
tools\home_sim\run.bat build       REM chỉ build
tools\home_sim\run.bat sim         REM không dùng — xem run.bat (build+run luôn)
```

Đóng cửa sổ SDL để thoát.

## Phụ thuộc đã stub

Simulator chỉ compile `home_screen.cc` + `ui_theme.cc` + `ui_bottom_nav.cc` thật; toàn bộ phần ESP-only được stub trong `stubs/`:

| Stub | Thay cho | Trả về |
|------|----------|--------|
| `stubs/config.h` | `main/boards/.../config.h` | DISPLAY_* macros |
| `stubs/reader/book_session.h` | `main/reader/book_session.h` | chỉ struct `ProgressPeek` |
| `stubs/reader/book_progress_cache.h` | idem | return false |
| `stubs/reader/sd_paths.h` | `main/boards/common/storage/sd_paths.h` | SD_PATH_BOOKS |
| `stubs/reader/book_read_error.h` | idem | enum BookReadError |
| `stubs/stubs.cc` | `screen_common*`, `vk_key_handler`, screen factories, `book_text_util`, `book_home_snapshot`, `book_library`, `book_progress_cache` | no-op |
| `stubs/fontpack_lvgl_stub.cc` | `main/display/font/fontpack_lvgl.cc` | Montserrat built-in theo size mapping |
| `stubs/pc_compat.h` (force-include) | — | `localtime_r` shim cho Windows |

## Lưu ý

- Font: simulator dùng Montserrat built-in (firmware thật dùng `font.fontpack`); **glyph Material Symbols (U+E000-F8FF) không có** → hiện thành box/tofu. Layout box, kích thước, canh lề vẫn chính xác.
- Color depth 32-bit (firmware 1-bit e-ink) → màu khác thật nhưng bố cục đúng.
- Không có status bar / không có hardware keys — `ScreenCreateStatusBar` trả height=0.
- Trạng thái home mặc định: `LoadLatestAbsPath()` trả "" nên vào **empty state** của card "Đang đọc dở".

### Để preview non-empty state

Sửa tạm trong `stubs/stubs.cc`:

```cpp
std::string LoadLatestAbsPath() { return "/sdcard/books/demo.epub"; }
```

và trong `stubs/stubs.cc` thêm:

```cpp
bool TryGet(const char* /*path*/, BookSession::ProgressPeek& out) {
    out = { .progress_x10 = 230, .reading_seconds = 7200, .daily_seconds = 600 };
    return true;
}
int Book_CachedProgressX10OrZero(const char*) { return 230; }
```

để xem card có bìa + progress 23% + "Đã đọc 2 giờ".
