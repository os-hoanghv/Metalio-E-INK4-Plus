# Phase 0 — Build Notes (ESP-IDF v6.1.1 / esp32s31)

Tóm tắt các fix/workaround để build firmware gốc Metalio E-Ink4-Plus bằng ESP-IDF v6.1.1.

## Source patches (đã commit vào `custom-vi`)

### 1. `components/78__uart-uhci/src/uart_uhci.cc` (line 188)
ESP-IDF v6.1.1 rename GDMA API:
- `gdma_get_alignment_constraints(gdma_channel_handle_t, gdma_alignment_info_t*)`
  → `gdma_get_channel_alignment_constraints(gdma_channel_handle_t, gdma_channel_alignment_info_t*)`

### 2. `main/boards/metalio-e-ink4-plus/display/output_lcd/lcd_driver.c` (line 895, 1087)
`lcd_ll_select_clk_src` và `lcd_ll_set_group_clock_coeff` đổi signature: argument 1 từ
`lcd_soc_handle_t` (lcd_cam_dev_t*) → `int group_id`. Group = 0 (xác nhận từ `lcd_hal_init(&lcd.hal, 0)`).

## Build workflow (Windows, không commit — chỉ ghi lại)

Repo nằm ở `C:\Users\Huang\Documents\Default Project\Metalio-E-INK4-Plus` (path dài). Kết hợp với số lượng
lớn `-I` flag (~200 dirs) → command line compile file dummy `project_elf_src_esp32s31.c` vượt giới hạn
Windows `CreateProcess` 32KB → "CreateProcess: The parameter is incorrect".

### Workaround:
1. **Junction**: `C:\m` → repo root
   ```
   mklink /J C:\m "C:\Users\Huang\Documents\Default Project\Metalio-E-Ink4-Plus"
   ```
2. **Short build dir**: `C:\b` (thay vì `<repo>/build/`)
3. **Tắt ccache** (giảm cmd line length): `idf.py --no-ccache`
4. **Patch build.ninja** sau configure: dòng `INCLUDES = -I...` cho target
   `CMakeFiles/Metalio-E-Ink4-Plus.elf.dir/project_elf_src_esp32s31.c.obj` thay bằng
   `INCLUDES = @"C:/b/toolchain/project_elf_includes.rsp"` và tạo file `.rsp` chứa các `-I` flag
   (31365 bytes). **Lưu ý**: set-content mặc định thêm BOM — cần strip 3-byte UTF-8 BOM.

### Helper script: `setup-idf.ps1` (đã commit)
Dot-source trước mỗi build: `. .\setup-idf.ps1` để set env paths cho ESP-IDF v6.1.1.

### Build/flash commands
```powershell
# Configure (chỉ lần đầu hoặc khi thay đổi sdkconfig.defaults)
idf.py --no-ccache -C C:\m -B C:\b set-target esp32s31

# Build
idf.py --no-ccache -C C:\m -B C:\b build
# (nếu link step fail với CreateProcess error, patch build.ninja như trên)

# Flash (thủ công vì idf.py flash bị lỗi path fontpack có khoảng trắng)
python -m esptool --chip esp32s31 -p COM7 -b 460800 --before=default-reset --after=hard-reset --no-stub `
  write-flash --flash-mode dio --flash-freq 80m --flash-size 16MB `
  0x2000 C:/b/bootloader/bootloader.bin `
  0x8000 C:/b/partition_table/partition-table.bin `
  0xd000 C:/b/ota_data_initial.bin `
  0xa80000 C:/b/mmap_build/device/resources/resources.bin `
  0x80000 C:/b/Metalio-E-Ink4-Plus.bin `
  0xae4000 C:/m/main/assets/fonts/font.fontpack `
  --skip-flashed

# Monitor
idf.py -C C:\m -B C:\b -p COM7 monitor
```

## Kết quả Phase 0
- Build OK: bootloader.bin (20KB) + Metalio-E-Ink4-Plus.bin (4.6MB) + font.fontpack (5MB)
- Flash OK qua COM7 (USB JTAG/serial)
- Boot OK: Metalio-E-Ink4-Plus v2.0.83, ESP-IDF v6.1.1-dirty
- Home screen hiển thị — thiết bị hoạt động bình thường
