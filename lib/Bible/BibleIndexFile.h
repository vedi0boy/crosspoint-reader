#pragma once

#include <cstdint>
#include <memory>
#include <string>

#include "BibleIndex.h"

namespace bible {

// Layout: docs/file-formats.md (bible_index.bin).
inline constexpr uint8_t BIBLE_INDEX_VERSION = 1;
inline constexpr const char* BIBLE_INDEX_FILE = "/bible_index.bin";

// sourceSize is the Bible EPUB's byte size, so a replaced file rebuilds the index.
bool saveBibleIndex(const std::string& path, const BibleIndex& index, uint32_t sourceSize);
std::unique_ptr<BibleIndex> loadBibleIndex(const std::string& path, uint32_t sourceSize);

}  // namespace bible
