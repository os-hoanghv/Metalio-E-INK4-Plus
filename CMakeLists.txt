# For more information about build system see
# https://docs.espressif.com/projects/esp-idf/en/latest/api-guides/build-system.html
cmake_minimum_required(VERSION 3.16)

set(PROJECT_VER "2.0.83")

add_compile_options(-Wno-missing-field-initializers)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(Metalio-E-Ink4-Plus)

# --- Note on Windows "command line too long" ------------------------------
# Khi thư mục source chứa khoảng trắng (vd
# `...\Default Project\Metalio-E-INK4-Plus`), Ninja rule
# `C_COMPILER__Metalio-E-Ink4-Plus.2eelf_unscanned_` inline toàn bộ -I flags
# cho target `project_elf_src_esp32s31.c.obj`, làm cmdline vượt giới hạn
# CreateProcess 32 kB của Windows → "command line too long".
# Workaround dài hạn: `tools/build.bat` gọi `idf.py reconfigure` rồi
# `python tools/patch_rspfile.py build` (chép `@$out.rsp` vào rules.ninja)
# rồi `idf.py build`. Chi tiết xem `tools/patch_rspfile.py`.

# 随 app 一并烧录 fontpack 到 font_data（替换 epd_font24）
set(FONTPACK_FILE "${CMAKE_SOURCE_DIR}/main/assets/fonts/font.fontpack")
if(EXISTS "${FONTPACK_FILE}")
    esptool_py_flash_to_partition(flash font_data "${FONTPACK_FILE}")
    message(STATUS "font_data flash: ${FONTPACK_FILE}")
else()
    message(WARNING "main/assets/fonts/font.fontpack missing — font_data will not be flashed")
endif()
