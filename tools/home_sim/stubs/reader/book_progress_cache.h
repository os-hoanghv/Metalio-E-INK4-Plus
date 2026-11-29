// Stub của reader/book_progress_cache.h — forward tới stub book_session.h.
#pragma once
#include "book_session.h"

namespace reader {
namespace book_progress_cache {
bool TryGet(const char* book_abs_path, BookSession::ProgressPeek& out);
void Upsert(const char* book_abs_path, const BookSession::ProgressPeek& peek);
void Erase(const char* book_abs_path);
}
}
