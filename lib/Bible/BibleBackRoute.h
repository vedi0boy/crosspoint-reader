#pragma once

#include <string_view>

namespace bible {
enum class BackDestination : unsigned char { Home, FileBrowser, BibleSections };
BackDestination readerBackDestination(std::string_view bookPath, bool longPress, bool backShortToFileBrowser);
}  // namespace bible
