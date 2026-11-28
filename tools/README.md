# Build Tools

Bộ tool hỗ trợ build firmware trên Windows, tránh lỗi
**"`CreateProcess failed. (is the command line too long?)`"** của ESP-IDF khi
project nằm trong thư mục có khoảng trắng (`...\Default Project\...`).

## Vấn đề

Khi build ESP-IDF (Ninja generator) với source chứa khoảng trắng trong
absolute path, target `project_elf_src_esp32s31.c.obj` nhận cmdline gồm toàn bộ
-I flags của mọi component → vượt giới hạn CreateProcess 32 kB trên Windows →
ninja báo:

```
CreateProcess failed. Command attempted: "...riscv32-esp-elf-gcc.exe -I... -I... -I..."
ninja: fatal: CreateProcess: The parameter is incorrect.
 (is the command line too long?)
```

`CMAKE_C_USE_RESPONSE_FILE_FOR_INCLUDES=ON` không có tác dụng với Ninja +
GCC toolchain (CMake chỉ apply cho MSVC). ESP-IDF chưa expose hook giữa
`idf.py reconfigure` (sinh lại `build/CMakeFiles/rules.ninja`) và lúc ninja
chạy nên không patch ngay trong CMake.

## Giải pháp

1. `patch_rspfile.py` — patch `rules.ninja` sau mỗi `reconfigure`: với mỗi
   `rule C_COMPILER__*` / `rule CXX_COMPILER__*` có `$INCLUDES` trong `command`,
   thay `$INCLUDES` bằng `@$out.rsp` kèm theo `rspfile = $out.rsp` /
   `rspfile_content = $INCLUDES`. Ninja giờ viết include flags ra file
   `.rsp` rồi truyền `@file` cho gcc (cmdline sẽ ngắn).
2. `build.bat` — wrapper thay cho `idf.py build`, tự động làm 3 bước:
   `idf.py reconfigure` → `python tools/patch_rspfile.py build\CMakeFiles\rules.ninja`
   → `idf.py build`. Có thể forward thêm args (`flash`, `app-flash`, ...).

## Cách dùng

Trong ESP-IDF shell environment (sau khi đã `export.ps1` hoặc
`idf_cmd_init.bat`), thay vì gọi `idf.py build/flash` trực tiếp, dùng:

```cmd
:: Build firmware
tools\build.bat build

:: Build + flash toàn bộ
tools\build.bat flash

:: Build + flash chỉ partition app
tools\build.bat app-flash

:: Build kèm monitor
tools\build.bat build monitor
```

Mọi arg sau `build.bat` được forward thẳng sang `idf.py`.

## ⚠️ KHÔNG gọi `ninja` (hay `idf.py build`) trực tiếp

Wrapper sinh ra chính vì lý do sau:

- Khi `tools\build.bat build` chạy, thứ tự 3 bước là:
  1. `idf.py reconfigure` — CMake sinh lại `build\CMakeFiles\rules.ninja`
     (strip patch cũ của mình).
  2. `python tools\patch_rspfile.py ...` — patch lại rule để dùng `@$out.rsp`.
  3. `idf.py build` — `idf.py` invokes CMake một lần nữa (idempotent, không
     sinh lại rule vì `CMakeLists.txt` không thay đổi) rồi gọi `ninja all`.
- Khi gọi thẳng `idf.py build` hoặc `ninja`:
  - CMake có thể sinh lại rules.ninja (do CMakeLists.txt đổi, do ninja
    tự re-check glob sources), sẽ strip patch → build fail với
    `CreateProcess: command line too long`.

Tóm lại: **luôn luôn** đi qua `tools\build.bat`, kể cả khi chỉ build bằng tay.

## Cách dùng thủ công

Nếu cần chạy từng bước:

```cmd
idf.py reconfigure
python tools\patch_rspfile.py build\CMakeFiles\rules.ninja
idf.py build
```

Patch script idempotent — chạy nhiều lần không sao; chỉ patch các rule
chưa có `rspfile = $out.rsp`.

## Cách phát hiện lỗi tái phát

Khi `idf.py reconfigure` chạy (kể cả kéo theo bởi `idf.py menuconfig`,
`fullclean`...), CMake sinh lại `rules.ninja` → patch bị mất. **Phải luôn**
chạy patch sau mỗi lần reconfigure. Đó là lý do có `build.bat`.

## Tệp đi kèm

- `tools/patch_rspfile.py` — patch script Python 3, idempotent
- `tools/build.bat` — wrapper Windows batch

## Yêu cầu

- ESP-IDF (test với v6.1.1; v5.5.6 cũng tương tự)
- Python 3 từ IDF virtualenv (`%IDF_PYTHON_ENV_PATH%` hoặc auto-detect tới
  `%USERPROFILE%\.espressif\python_env\idf*` đang có)
- `idf.py` reachable qua PATH sau khi đã source environment ESP-IDF
