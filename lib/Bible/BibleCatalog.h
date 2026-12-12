#pragma once

#include <cstdint>
#include <string_view>

namespace bible {

// Bible Mode is keyed on this path (docs/adr/0001). The SD card ignores letter
// case, so any capitalization of it is the Bible.
inline constexpr const char* BIBLE_PATH = "/jw/nwt_E.epub";
bool isBiblePath(std::string_view path);

enum class Section : uint8_t { HebrewAramaic, ChristianGreek };
enum class BookGroup : uint8_t { Law, History, Poetry, Prophets, Gospels, Acts, Letters, Revelation };
enum class Shade : uint8_t { Dark, Medium, Light };

struct BookInfo {
  const char* abbreviation;
  const char* name;
  Section section;
  BookGroup group;
  uint8_t chapterCount;
};

inline constexpr int BOOK_COUNT = 66;
inline constexpr int CHAPTER_COUNT = 1189;
inline constexpr int SECTION_COUNT = 2;

// Books are numbered 0 (Genesis) to 65 (Revelation).
const BookInfo& bookInfo(int book);
int firstBookOf(Section section);
int bookCountOf(Section section);
// Position of the book's chapter 1 among all 1189 chapters.
int firstChapterSlot(int book);
Shade shadeOf(BookGroup group);

}  // namespace bible
