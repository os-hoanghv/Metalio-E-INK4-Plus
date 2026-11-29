// main_pc.cc — Entry point cho home_screen simulator (SDL + LVGL).
// Tạo cửa sổ SDL 684×1216, init LVGL, render HomeScreen::Create(), tick loop.
//
// Không include <SDL2/SDL.h> trực tiếp trong main() để tránh macro
// `main -> SDL_main` (gây undefined WinMain). LVGL SDL driver tự pump SDL events
// trong lv_timer_handler(); ta chỉ cần feed tick + sleep. Lay SDL_Window* qua
// lv_sdl_window_get_window() để set vị trí giữa màn hình + bật title bar.
#include "lvgl.h"
#include "drivers/sdl/lv_sdl_window.h"

#include "display/screen/home_screen/home_screen.h"

#include <chrono>
#include <cstdio>
#include <thread>

// Đặt SDL_Window.setPosition / bordered thông qua SDL API headers — nhưng
// include SDL2/SDL.h define macro `main` → dùng chỉ SDL_video.h functions info.
// Cách an toàn: khai báo extern prototypes cho 2 hàm SDL cần.
extern "C" {
    typedef struct SDL_Window SDL_Window;
    void SDL_SetWindowPosition(SDL_Window* window, int x, int y);
    void SDL_SetWindowBordered(SDL_Window* window, int bordered);
}

int main() {
    setvbuf(stderr, nullptr, _IONBF, 0);
    setvbuf(stdout, nullptr, _IONBF, 0);
    lv_init();

    // Tạo cửa sổ SDL kích thước thật của thiết bị.
    const int32_t hor_res = 684;
    const int32_t ver_res = 1216;
    lv_display_t* disp = lv_sdl_window_create(hor_res, ver_res);
    if (!disp) {
        fprintf(stderr, "Failed to create SDL window\n");
        return 1;
    }
    lv_sdl_window_set_title(disp, "Metalio E-Ink4-Plus - Home Simulator");

    // Cửa sổ 684×1216 quá to cho desktop → zoom 0.6 (≈410×730) vừa desktop.
    lv_sdl_window_set_zoom(disp, 0.6f);

    // Bật title bar / borders để user có thể di chuyển cửa sổ.
    SDL_Window* win = lv_sdl_window_get_window(disp);
    if (win) {
        SDL_SetWindowBordered(win, 1);
        // Căn giữa màn hình desktop.
        // SDL_WINDOWPOS_CENTERED = 0x2FFF0000, dùng trực tiếp vì không include header
        const int SDL_WINDOWPOS_CENTERED = 0x2FFF0000;
        SDL_SetWindowPosition(win, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    }

    // Chuột + bàn phím như indev cho debug tương tác.
    lv_indev_t* mouse = lv_sdl_mouse_create();
    if (mouse) lv_indev_set_display(mouse, disp);
    (void)mouse;
    lv_indev_t* kb = lv_sdl_keyboard_create();
    if (kb) lv_indev_set_display(kb, disp);
    (void)kb;

    lv_obj_t* scr = HomeScreen::Create();
    lv_screen_load(scr);
    extern lv_obj_t* g_sim_active_scr;
    g_sim_active_scr = scr;

    // Tick loop.
    using clock = std::chrono::steady_clock;
    auto tick_last = clock::now();
    while (true) {
        auto now = clock::now();
        auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            now - tick_last).count();
        if (elapsed_ms > 0) {
            lv_tick_inc(static_cast<uint32_t>(elapsed_ms));
            tick_last = now;
        }
        lv_timer_handler();
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return 0;
}
