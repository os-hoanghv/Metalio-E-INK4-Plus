// Stub của reader/book_read_error.h — chỉ giữ enum BookReadError.
#pragma once

namespace reader {
enum class BookReadError {
    kNone,
    kFileIo,
    kInvalidData,
    kUnsupported,
    kNoMemory,
    kCacheIo,
    kCancelled,
};
}  // namespace reader
