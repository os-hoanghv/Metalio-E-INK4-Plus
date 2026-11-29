// Minimal stub cho reader/book_session.h — chỉ giữ struct ProgressPeek
// mà home_screen.cc/ui_theme.cc thực sự cần. Header thật phụ thuộc quá nhiều
// ESP-only modules (ebook_document.h, epub_document.h, book_disk_cache.h,
// book_toc.h, book_bookmarks.h, txt_chapter.h) → không build được trên PC.
#pragma once

#include <cstdint>

namespace reader {

class BookSession {
public:
    struct ProgressPeek {
        int progress_x10 = -1;
        uint32_t reading_seconds = 0;
        uint32_t daily_seconds = 0;
    };
};

}  // namespace reader
