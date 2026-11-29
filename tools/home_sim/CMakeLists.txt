cmake_minimum_required(VERSION 3.16)
project(home_sim CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)

# --- Paths ---
set(REPO_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)
set(MAIN_DIR ${REPO_ROOT}/main)
set(LVGL_DIR ${REPO_ROOT}/managed_components/lvgl__lvgl)

# --- SDL2 ---
# Dùng SDL2 dev MinGW đã cài vào C:\Users\Huang\tools\SDL2
# Include path là thư mục CHA của SDL2/ để <SDL2/SDL.h> resolve đúng.
set(SDL2_ROOT "C:/Users/Huang/tools/SDL2/SDL2-2.30.10")
set(SDL2_INCLUDE_DIR ${SDL2_ROOT}/x86_64-w64-mingw32/include)
set(SDL2_LIB_DIR     ${SDL2_ROOT}/x86_64-w64-mingw32/lib)
set(SDL2_DLL         ${SDL2_ROOT}/x86_64-w64-mingw32/bin/SDL2.dll)
if(NOT EXISTS ${SDL2_INCLUDE_DIR}/SDL2/SDL.h)
    message(FATAL_ERROR "SDL2 headers not found at ${SDL2_INCLUDE_DIR}/SDL2/SDL.h")
endif()

# --- LVGL ---
set(LV_CONF_PATH ${CMAKE_CURRENT_SOURCE_DIR}/lv_conf.h CACHE FILEPATH "Path to lv_conf.h")
# LVGL's own CMakeLists đọc LV_CONF_PATH để locate config
add_subdirectory(${LVGL_DIR} ${CMAKE_BINARY_DIR}/lvgl_build)

# Truyền SDL2 include path cho LVGL target để SDL driver compile được
target_include_directories(lvgl PUBLIC ${SDL2_INCLUDE_DIR})

# --- Includes ---
# Stub headers phải được tìm TRƯỚC để config.h/book_session.h/sd_paths.h
# stub win over real ESP-only headers.
set(STUBS_INC ${CMAKE_CURRENT_SOURCE_DIR}/stubs)
set(MAIN_INC
    ${MAIN_DIR}
    ${MAIN_DIR}/display
    ${MAIN_DIR}/display/ui
    ${MAIN_DIR}/display/font
    ${MAIN_DIR}/display/screen
    ${MAIN_DIR}/display/screen/home_screen
    ${MAIN_DIR}/display/screen/book_screen
    ${MAIN_DIR}/display/screen/settings_screen
    ${MAIN_DIR}/display/screen/network_screen
    ${MAIN_DIR}/reader
)

# --- Sources ---
set(SIM_SOURCES
    src/main_pc.cc
    stubs/stubs.cc
    stubs/fontpack_lvgl_stub.cc
    ${MAIN_DIR}/display/screen/home_screen/home_screen.cc
    ${MAIN_DIR}/display/ui/ui_theme.cc
    ${MAIN_DIR}/display/ui/ui_bottom_nav.cc
)

# --- Executable ---
add_executable(home_sim ${SIM_SOURCES})

# Include order: stubs first so config.h stub shadows board config.h
target_include_directories(home_sim PRIVATE
    ${STUBS_INC}
    ${MAIN_INC}
    ${LVGL_DIR}
    ${LVGL_DIR}/src
    ${SDL2_INCLUDE_DIR}
)

# Force-include pc_compat.h cho mọi nguồn (localtime_r shim cho Windows).
target_compile_options(home_sim PRIVATE -include ${CMAKE_CURRENT_SOURCE_DIR}/stubs/pc_compat.h)

target_link_libraries(home_sim PRIVATE
    lvgl
    ${SDL2_LIB_DIR}/libSDL2.dll.a
)

# Copy SDL2.dll bên cạnh exe
add_custom_command(TARGET home_sim POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${SDL2_DLL} $<TARGET_FILE_DIR:home_sim>/SDL2.dll)

# Copy font TTF assets (Arial có Vietnamese) vào build dir để tiny_ttf load
add_custom_command(TARGET home_sim POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:home_sim>/assets)

# Copy MinGW runtime DLLs bên cạnh exe (để chạy không cần set PATH)
set(MINGW_BIN_DIR "C:/Users/Huang/tools/mingw64/bin")
foreach(dll
    libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll
    libatomic-1.dll libgomp-1.dll libquadmath-0.dll)
    add_custom_command(TARGET home_sim POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${MINGW_BIN_DIR}/${dll} $<TARGET_FILE_DIR:home_sim>/${dll})
endforeach()

# Run target
add_custom_target(run
    COMMAND $<TARGET_FILE:home_sim>
    DEPENDS home_sim
    WORKING_DIRECTORY $<TARGET_FILE_DIR:home_sim>)
