﻿# Phase 0 â€” Build Notes (ESP-IDF v6.1.1 / esp32s31)

TÃ³m táº¯t cÃ¡c fix/workaround Ä‘á»ƒ build firmware gá»‘c Metalio E-Ink4-Plus báº±ng ESP-IDF v6.1.1.

## Source patches (Ä‘Ã£ commit vÃ o `custom-vi`)

### 1. `components/78__uart-uhci/src/uart_uhci.cc` (line 188)
ESP-IDF v6.1.1 rename GDMA API:
- `gdma_get_alignment_constraints(gdma_channel_handle_t, gdma_alignment_info_t*)`
  â†’ `gdma_get_channel_alignment_constraints(gdma_channel_handle_t, gdma_channel_alignment_info_t*)`

### 2. `main/boards/metalio-e-ink4-plus/display/output_lcd/lcd_driver.c` (line 895, 1087)
`lcd_ll_select_clk_src` vÃ  `lcd_ll_set_group_clock_coeff` Ä‘á»•i signature: argument 1 tá»«
`lcd_soc_handle_t` (lcd_cam_dev_t*) â†’ `int group_id`. Group = 0 (xÃ¡c nháº­n tá»« `lcd_hal_init(&lcd.hal, 0)`).

## Build workflow (Windows, khÃ´ng commit â€” chá»‰ ghi láº¡i)

Repo náº±m á»Ÿ `C:\Users\Huang\Documents\Default Project\Metalio-E-INK4-Plus` (path dÃ i). Káº¿t há»£p vá»›i sá»‘ lÆ°á»£ng
lá»›n `-I` flag (~200 dirs) â†’ command line compile file dummy `project_elf_src_esp32s31.c` vÆ°á»£t giá»›i háº¡n
Windows `CreateProcess` 32KB â†’ "CreateProcess: The parameter is incorrect".

### Workaround:
1. **Junction**: `C:\metalio4plus` â†’ repo root
   ```
   mklink /J C:\metalio4plus "C:\Users\Huang\Documents\Default Project\Metalio-E-Ink4-Plus"
   ```
2. **Short build dir**: `C:\b` (thay vÃ¬ `<repo>/build/`)
3. **Táº¯t ccache** (giáº£m cmd line length): `idf.py --no-ccache`
4. **Patch build.ninja** sau configure: dÃ²ng `INCLUDES = -I...` cho target
   `CMakeFiles/Metalio-E-Ink4-Plus.elf.dir/project_elf_src_esp32s31.c.obj` thay báº±ng
   `INCLUDES = @"C:/fw-built/toolchain/project_elf_includes.rsp"` vÃ  táº¡o file `.rsp` chá»©a cÃ¡c `-I` flag
   (31365 bytes). **LÆ°u Ã½**: set-content máº·c Ä‘á»‹nh thÃªm BOM â€” cáº§n strip 3-byte UTF-8 BOM.

### Helper script: `setup-idf.ps1` (Ä‘Ã£ commit)
Dot-source trÆ°á»›c má»—i build: `. .\setup-idf.ps1` Ä‘á»ƒ set env paths cho ESP-IDF v6.1.1.

### Build/flash commands
```powershell
# Configure (chá»‰ láº§n Ä‘áº§u hoáº·c khi thay Ä‘á»•i sdkconfig.defaults)
idf.py --no-ccache -C C:\metalio4plus -B C:\fw-built set-target esp32s31

# Build
idf.py --no-ccache -C C:\metalio4plus -B C:\fw-built build
# (náº¿u link step fail vá»›i CreateProcess error, patch build.ninja nhÆ° trÃªn)

# Flash (thá»§ cÃ´ng vÃ¬ idf.py flash bá»‹ lá»—i path fontpack cÃ³ khoáº£ng tráº¯ng)
python -m esptool --chip esp32s31 -p COM7 -b 460800 --before=default-reset --after=hard-reset --no-stub `
  write-flash --flash-mode dio --flash-freq 80m --flash-size 16MB `
  0x2000 C:/fw-built/bootloader/bootloader.bin `
  0x8000 C:/fw-built/partition_table/partition-table.bin `
  0xd000 C:/fw-built/ota_data_initial.bin `
  0xa80000 C:/fw-built/mmap_build/device/resources/resources.bin `
  0x80000 C:/fw-built/Metalio-E-Ink4-Plus.bin `
  0xae4000 C:/metalio4plus/main/assets/fonts/font.fontpack `
  --skip-flashed

# Monitor
idf.py -C C:\metalio4plus -B C:\fw-built -p COM7 monitor
```

## Káº¿t quáº£ Phase 0
- Build OK: bootloader.bin (20KB) + Metalio-E-Ink4-Plus.bin (4.6MB) + font.fontpack (5MB)
- Flash OK qua COM7 (USB JTAG/serial)
- Boot OK: Metalio-E-Ink4-Plus v2.0.83, ESP-IDF v6.1.1-dirty
- Home screen hiá»ƒn thá»‹ â€” thiáº¿t bá»‹ hoáº¡t Ä‘á»™ng bÃ¬nh thÆ°á»ng
