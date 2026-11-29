// pc_compat.h — Force-included cho mọi nguồn của home_sim.
// Bù các POSIX function thiếu trên Windows MinGW.
#pragma once

#include <ctime>

// MinGW không có localtime_r (POSIX). Dùng localtime_s (Windows CRT).
inline struct tm* localtime_r(const time_t* t, struct tm* out) {
    if (localtime_s(out, t) != 0) return nullptr;
    return out;
}
