# Stitch "E-Ink Paper" → Metalio firmware — bản dịch design

Tài liệu này map 22 screen Stitch (thư mục `docs/design-stitch/`) sang code LVGL/C++ của firmware Metalio E-Ink4-Plus.

- Design system gốc: `99-design-system/DESIGN.md`
- Viewport design: **390 × 884 px** (mobile)
- Viewport thiết bị: **684 × 1216 px**, LVGL **1-bit** (`CONFIG_LV_COLOR_DEPTH=1`)
- Hệ số scale theo chiều rộng: **~1.75×**; chiều cao design dài hơn thiết bị ~15% → phải nén spacing dọc hoặc cho phép scroll.

---

## 0. Kết luận quan trọng trước khi code

### 0.1. Màn hình chỉ có 1-bit, không có gray fill

Design dùng `#F7F6F2` (paper), `#E5E5E0` (active fill), shadow mờ. Firmware LVGL đang là **1-bit**, nên:

| Design | Cách dựng trên firmware |
|---|---|
| Paper `#F7F6F2` | Nền **trắng** |
| Card `#FFFFFF` + border 1.5px | Nền trắng + border **2px đen** |
| Active fill `#E5E5E0` | **Đảo màu**: nền đen, chữ trắng (hoặc pattern dither 25–50% nếu muốn nhẹ hơn) |
| Shadow / blur / gradient | **Bỏ hoàn toàn** |
| Radius 4px | **6px** (4 × 1.75, làm tròn) |
| Border 1.5px | **2px** |
| Margin 16px | **28px** |
| Gutter 8px | **14px** |
| Touch target 44px | **72–80px** |
| Font 13/15/17/20/24px | **23/26/30/35/42px** |

Đây vẫn giữ đúng tinh thần "ink on paper + bold borders" và tránh ghosting.

### 0.2. Fontpack hiện tại THIẾU glyph tiếng Việt

Đã dump `main/assets/fonts/font.fontpack` (EFNT v1):

- Sizes: **18, 25, 28, 30, 36**
- 25 và 30 có `Đ/đ` nhưng **KHÔNG có** `ộ (U+1ED9)`, `ấ (U+1EA5)`, `ơ (U+01A1)`, `ư (U+01B0)`, `ệ (U+1EC7)`.
- 18/28/36 chỉ có 333 glyph (ASCII cơ bản).

→ Muốn UI tiếng Việt đầy đủ **bắt buộc rebuild fontpack** bằng font có Vietnamese (Inter / Be Vietnam Pro / Noto Sans). Đây là việc của Phase B, làm trước Phase D/F.

### 0.3. Reader đã hỗ trợ TTF/OTF từ SD

- `book_reader_prefs.h`: `font` = file trong `fonts/` (.ef) hoặc `fonts_ttf/` (TTF/OTF), `font_size` 20–80px.
- Default hiện tại: `misans_40_2.ef` trên SD (`SD_PATH_BOOK_FONT`).
- → Có thể ship **Literata-Regular.ttf** trong `/metalio/e-ink/fonts_ttf/` và set default, không cần nhét Literata vào fontpack.

---

## 1. Design tokens → code

Nên tạo `main/display/ui/ui_theme.h/.cc` (mới) làm nguồn duy nhất:

```cpp
namespace UiTheme {
constexpr lv_coord_t kBorder = 2;
constexpr lv_coord_t kRadius = 6;
constexpr lv_coord_t kMargin = 28;      // 16 design
constexpr lv_coord_t kGutter = 14;      // 8 design
constexpr lv_coord_t kCardPad = 21;     // 12 design
constexpr lv_coord_t kTouchMin = 72;    // 44 design
constexpr lv_coord_t kRowMin = 84;      // 48 design
constexpr lv_coord_t kNavH = 96;
constexpr lv_coord_t kProgressH = 8;

const lv_font_t* Font(int px);          // wrapper fontpack_lv_font_get(px, 2)
const lv_font_t* FontBold(int px);      // fontpack_lv_font_get(px, 4)

void ApplyScreen(lv_obj_t* scr);        // trắng, chữ đen, font UI
lv_obj_t* Card(lv_obj_t* parent);       // trắng + border 2px + radius 6
lv_obj_t* InkButton(lv_obj_t* parent, const char* text, bool primary);
lv_obj_t* Chip(lv_obj_t* parent, const char* text, bool selected);
lv_obj_t* ListRow(lv_obj_t* parent, const char* icon, const char* title,
                  const char* subtitle, bool chevron);
lv_obj_t* Progress(lv_obj_t* parent, int percent);
void SetSelected(lv_obj_t* obj, bool selected); // đảo đen/trắng
}
```

Quy ước style:

- Text thường: `fontpack_lv_font_get(30, 2)` (body), `25` (label), `23` (caption).
- Heading: `fontpack_lv_font_get(35/42, 4)` sau khi rebuild fontpack; trước đó dùng `30,4`.
- Không dùng `lv_obj_set_style_shadow_*`, `bg_grad`, `opa` trung gian.
- Selected chip/button: `bg_color=black`, `text_color=white`, border đen.
- Divider: `lv_obj_set_style_bg_color(black)`, height 2px.

---

## 2. Map từng screen

### 2.1. Home — `01-home`

Design là **reading dashboard**, không phải app grid:

1. Header: `Trang Chủ` + refresh + avatar
2. Date line: `Thứ Ba, 14 Tháng 5 • 2025`
3. Card "ĐANG ĐỌC DỞ": cover, title, author, page 42/180, progress 23%, nút `Đọc tiếp ngay →`
4. 2 quick tile: `Thư viện 148 cuốn`, `Truyền Wi-Fi Sẵn sàng`
5. Card "ĐỌC GẦN ĐÂY": 2 sách + progress + nút `Đọc` / `Đọc lại`
6. Card "Mục tiêu hôm nay": 35/45 phút + progress
7. Bottom nav: `Trang chủ / Thư viện / Bộ nhớ / Cài đặt`

Code points:

| Thành phần | File / hàm |
|---|---|
| Khung screen + header | `home_screen/home_screen.cc` (`HomeScreen::Create`) |
| Hero cũ (clock/weather) | `home_screen/home_hero.cc`, `home_hero_build.cc` — **thay bằng dashboard** hoặc giữ làm page 2 |
| Grid app cũ | `home_screen/home_screen.cc` (`Home_FillAppsPage`), `home_apps_slash.cc` |
| Card đang đọc | mới `home_screen/home_dashboard.cc`; data từ `book_screen/shelf/book_home.cc` + NVS last book |
| Cover | `book_screen/shelf/book_bookshelf.cc` (`CreateBookCoverCell`) hoặc `book_cover_loader` |
| Recent books | cần API list history; tạm dùng 2 sách gần nhất từ `BookHome`/NVS |
| Daily goal | cần nguồn reading-time; nếu chưa có, ẩn card hoặc dùng placeholder NVS |
| Quick tile Library | `BookScreen::Create` |
| Quick tile Wi-Fi | `CloudScreen::Create` / transfer page |
| Bottom nav | mới `main/display/ui/ui_bottom_nav.cc` |

**Cần chốt**: app grid cũ đi đâu? (xem §5-Q1)

### 2.2. Reader — `02`, `03`, `04`, `05`

- Header: back + `Reader View` + wifi/pin/time + avatar.
- Chapter label nhỏ + rule đen.
- Body: Literata, 30–35px, line-height ~1.6, paragraph gap lớn.
- Footer: progress bar 4px + `Trang 42/180 (23%)` + `Còn 12 phút`.
- 3 nút dưới: `< Trước`, `Aa Tùy chỉnh`, `Sau >`.
- Sheet tùy chỉnh (`03`): stepper `- 18pt +`, font chips `Serif / Sans / Cổ điển`, giãn dòng `Hẹp / Vừa / Rộng`, lề `Nhỏ / Vừa / Rộng`.
- `04` top progress bar, `05` bottom progress bar variants.

Code points:

| Thành phần | File |
|---|---|
| Body layout / margins | `book_screen/reader/book_reader_body.cc` |
| Overlay header/footer | `book_screen/reader/book_reader_overlay.cc` |
| Footer progress | `book_screen/reader/book_toc_footer.cc` |
| Prefs/defaults | `book_screen/reader/book_reader_prefs.cc/.h` |
| Settings sheet | `book_screen/settings/book_settings_sheet.cc` |
| Font UI | `book_screen/settings/book_settings_font_ui.cc` |
| Options UI | `book_screen/settings/book_settings_opts_ui.cc` |
| TTF import/convert | `book_screen/settings/book_ttf_actions.cc`, `book_font_runtime.cc` |

Presets cần thêm (NVS `reader/preset`):

- **Tiếng Việt gọn**: font 30, spacing 1, para_gap 32, margin 16/16/20/20, AA off
- **Tiếng Việt thoải mái**: font 35, spacing 2, para_gap 80, margin 28/28/32/32, AA off
- **English classic**: font 30, spacing 1, para_gap 56, margin 40, AA on

### 2.3. Library — `06`, `07`, `08`

- Search bar, filter chips `Tất cả / Đang đọc / Chưa đọc`, sort dropdown, list/grid toggle.
- Book card: cover nhỏ, title, author, format badge (EPUB/MOBI/PDF), progress, nút `Đọc`.
- Pagination footer `1 / 30`.

Code points:

- `book_screen/shelf/book_home.cc` (library home)
- `book_screen/shelf/book_bookshelf.cc` (grid)
- `book_screen/shelf/book_shelf_list.cc` (list)
- `book_screen/shelf/book_shelf_ops.h`
- `book_screen/book_nav.h` (`RequestRenderBookshelfPage`)

### 2.4. Storage — `09`, `10`, `11`

- Storage summary (used/total, Books/Documents/System).
- Breadcrumb + folder/file list + multi-select + custom TV.
- Design này **chưa có screen tương ứng** trong firmware.

Lựa chọn:

- **A**: screen `StorageScreen` built-in mới (dùng cho bottom nav `Bộ nhớ`), đồng thời thay thế kApp "file browser".
- **B**: giữ file browser là kApp SD; bottom nav `Bộ nhớ` mở kApp đó (không hoạt động nếu chưa cài).
- **C**: bỏ tab Bộ nhớ, chỉ giữ 3 tab.

### 2.5. Settings — `12`–`20`

Design gom 6 nhóm:

1. Device card: `Metalio Pocket 4 Plus`, `PaperOS 2.4 · Carta 1200`, pin, bộ nhớ
2. `Hiển thị & E-Ink`
3. `Chế độ đọc & Điều khiển`
4. `Kết nối & Đồng bộ`
5. `Thư viện & Bộ nhớ`
6. `Hệ thống & Nguồn điện`
7. `Tài khoản & Thiết bị`

Sub-screens:

- `14` reading controls 3×3 tap mapping
- `15` reading controls tabs
- `16` single method
- `17` display: refresh mode (Carta 1200 / Regal / A2), refresh every 5/10 pages/chapter/never, transition (Tức thì / Cuộn mượt / Lật 3D)
- `18` screen saver: source (book cover / custom image), aspect (Crop / Giãn / Vừa vặn), auto sleep 3/5/10/15 phút, auto power off 1/4/8/24 giờ
- `19` line spacing
- `20` font edit / import

Code points:

- `settings_screen/settings_screen.cc` (13 tab hiện tại → 6 nhóm + sub-page)
- `settings_screen/settings_pager_tab.cc` (reading controls)
- `settings_screen/settings_power_tab.cc` (sleep/shutdown)
- `settings_screen/settings_theme_tab.cc` (display/e-ink)
- `settings_screen/settings_storage_tab.cc`
- `settings_screen/settings_about_tab.cc` (device card, account)
- `settings_screen/settings_language_tab.cc`

### 2.6. Standby / Wallpaper — không có trong export

Stitch không export 2 screen này. Dùng cùng token:

- Standby: clock lớn (font 120–160), date, pin, book cover hoặc wallpaper, overlay text.
- Wallpaper picker: grid 2 cột, mode chips `Một ảnh / Tất cả / Theo thư mục`, folder breadcrumb, preview.

Code points:

- `standby_screen/standby_screen.cc` (`StandbyVariant`, `MountVariant`)
- `standby_screen/standby_classic.cc`
- `standby_screen/standby_wallpaper.cc`
- `wallpaper_screen/wallpaper_screen.cc`
- `wallpaper_screen/wallpaper_list.cc`
- `wallpaper_screen/wallpaper_active.cc`
- `wallpaper_screen/wallpaper_multi.cc`

### 2.7. App icons — `21`

- Icon line 1-bit, stroke 2px, 48/64px.
- Nguồn: `main/assets/icons/` + `main/assets/device/` → regen `resources.bin`, flash `@0xa80000`.
- Icon mới cần: Book, Library, Storage, Settings, Apps, Memo, Pomodoro, Shortcut, Battery, File.

---

## 3. Font plan (Phase B)

### 3.1. UI — Inter

- Nguồn: Google Fonts OFL (`Inter-Regular.ttf`, `Inter-SemiBold.ttf`, `Inter-Bold.ttf`).
- Charset `tools/fontpack/charset_vi.txt`:
  - ASCII `U+0020–007E`
  - Latin-1 `U+00A0–00FF`
  - Latin Ext-A/B `U+0100–024F`
  - Vietnamese `U+1E00–1EFF`
  - punctuation `U+2010–2027`, `U+2030–205E`
  - symbols dùng trong UI: `→ ← ↑ ↓ • … “ ” ‘ ’ – —`
- Variants đề xuất:
  - `21:2, 23:2, 25:2, 26:2, 30:2, 36:2, 42:2` → Inter Regular
  - `25:4, 30:4, 36:4, 42:4` → Inter SemiBold/Bold
  - giữ `18:2` cho status bar nhỏ nếu cần
- Build bằng `--variant-map` để map từng size:bpp → TTF.
- Kích thước dự kiến < 2 MB (Latin+Việt, không CJK) → thay fontpack 4.98 MB hiện tại, còn dư partition 5 MB.
- Trung vẫn dùng SD `extended-fonts.fontpack` (cơ chế có sẵn).

### 3.2. Reader — Literata

- Ship `Literata-Regular.ttf` + `Literata-Italic.ttf` vào SD `/metalio/e-ink/fonts_ttf/`.
- Set default NVS `reader/font = Literata-Regular.ttf`, `reader/font_size = 35`.
- Hoặc convert sang `.ef` bằng TTF converter trên máy để đọc nhanh hơn (tùy chọn).

### 3.3. Verify

- `freetype-py` trong venv riêng (`tools/fontpack/.venv`), không dùng IDF env.
- Script check glyph: `ộ ấ ơ ư ệ đ Đ ă â ê ô` ở tất cả size/bpp.
- Boot test: Home, Settings, Reader, dialog đều hiển thị tiếng Việt đúng.

---

## 4. Thứ tự thực hiện đề xuất

| Phase | Nội dung | Phụ thuộc |
|---|---|---|
| 0.5 | `ui_theme` + bottom nav shell + design tokens | — |
| A | Ẩn Baiwen AI | — |
| B | Rebuild fontpack Inter + Literata SD | 0.5 |
| C | Reader defaults + presets + sheet theo design | B |
| D | Home dashboard + app grid page 2 | 0.5, B |
| E | Settings 6 nhóm + display/reading sub-screens | 0.5, B |
| F | Standby + Wallpaper theo token | 0.5 |
| G | vi-VN full localization | B |
| H | 5 kApps + Storage (nếu chọn built-in) | A–G |
| I | Integration, smoke test, tag | tất cả |

---

## 5. Quyết định cần chốt

### Q1 — Home layout

Design là dashboard, code hiện tại là hero + grid app 3 cột.

- **A (đề xuất)**: Dashboard là page 1; app grid thành page 2 (vuốt lên hoặc nút `Ứng dụng`). Giữ truy cập kApps, đúng design page 1.
- **B**: Dashboard thuần; app grid tách thành screen `Ứng dụng` riêng (icon header).
- **C**: Dashboard trên + app grid dưới (scroll dọc).

### Q2 — Bottom nav + Library/Storage

- **A (đề xuất)**: 4 tab `Trang chủ / Thư viện / Bộ nhớ / Cài đặt`.
  - Thư viện → `BookScreen` library có sẵn.
  - Bộ nhớ → `StorageScreen` built-in mới (thay file-browser kApp).
  - Cài đặt → Settings mới.
- **B**: 4 tab, nhưng Bộ nhớ mở file-browser kApp (phụ thuộc SD).
- **C**: Không bottom nav; giữ navigation hiện tại, chỉ restyle.

### Q3 — Font

- **A (đề xuất)**: Rebuild fontpack Inter + Vietnamese; Literata TTF trên SD; Trung qua SD extension.
- **B**: Giữ MiSans; bổ sung Vietnamese qua `extended-fonts.fontpack` trên SD (UI phụ thuộc SD, chậm lần đầu).
- **C**: Giữ nguyên, chấp nhận thiếu glyph Việt (không khuyến nghị).

---

## 6. Ghi chú kỹ thuật

- `fontpack_lv_font_get(size, bpp)` không scale; phải build đúng size.
- UI hiện dùng chủ yếu `30,2` và `25,2`; `30,4` là "bold".
- `home_gray_dither_l8` chỉ dùng cho ảnh, không dùng cho text.
- E-ink refresh: tránh animation; dùng `epd_refresh` partial; không full refresh mỗi tap.
- Touch: `UiSx/UiSy` đã có scale helper; dùng nhất quán.
- Mọi text mới phải thêm key vào `lang_config.h` + `lang_home.cc` (vi-VN).
