#include "BibleCatalog.h"

namespace bible {
namespace {

constexpr Section H = Section::HebrewAramaic;
constexpr Section G = Section::ChristianGreek;
using BG = BookGroup;

constexpr BookInfo BOOKS[BOOK_COUNT] = {
    {"Ge", "Genesis", H, BG::Law, 50},
    {"Ex", "Exodus", H, BG::Law, 40},
    {"Le", "Leviticus", H, BG::Law, 27},
    {"Nu", "Numbers", H, BG::Law, 36},
    {"De", "Deuteronomy", H, BG::Law, 34},
    {"Jos", "Joshua", H, BG::History, 24},
    {"Jg", "Judges", H, BG::History, 21},
    {"Ru", "Ruth", H, BG::History, 4},
    {"1Sa", "1 Samuel", H, BG::History, 31},
    {"2Sa", "2 Samuel", H, BG::History, 24},
    {"1Ki", "1 Kings", H, BG::History, 22},
    {"2Ki", "2 Kings", H, BG::History, 25},
    {"1Ch", "1 Chronicles", H, BG::History, 29},
    {"2Ch", "2 Chronicles", H, BG::History, 36},
    {"Ezr", "Ezra", H, BG::History, 10},
    {"Ne", "Nehemiah", H, BG::History, 13},
    {"Es", "Esther", H, BG::History, 10},
    {"Job", "Job", H, BG::Poetry, 42},
    {"Ps", "Psalms", H, BG::Poetry, 150},
    {"Pr", "Proverbs", H, BG::Poetry, 31},
    {"Ec", "Ecclesiastes", H, BG::Poetry, 12},
    {"Ca", "Song of Solomon", H, BG::Poetry, 8},
    {"Isa", "Isaiah", H, BG::Prophets, 66},
    {"Jer", "Jeremiah", H, BG::Prophets, 52},
    {"La", "Lamentations", H, BG::Prophets, 5},
    {"Eze", "Ezekiel", H, BG::Prophets, 48},
    {"Da", "Daniel", H, BG::Prophets, 12},
    {"Ho", "Hosea", H, BG::Prophets, 14},
    {"Joe", "Joel", H, BG::Prophets, 3},
    {"Am", "Amos", H, BG::Prophets, 9},
    {"Ob", "Obadiah", H, BG::Prophets, 1},
    {"Jon", "Jonah", H, BG::Prophets, 4},
    {"Mic", "Micah", H, BG::Prophets, 7},
    {"Na", "Nahum", H, BG::Prophets, 3},
    {"Hab", "Habakkuk", H, BG::Prophets, 3},
    {"Zep", "Zephaniah", H, BG::Prophets, 3},
    {"Hag", "Haggai", H, BG::Prophets, 2},
    {"Zec", "Zechariah", H, BG::Prophets, 14},
    {"Mal", "Malachi", H, BG::Prophets, 4},
    {"Mt", "Matthew", G, BG::Gospels, 28},
    {"Mr", "Mark", G, BG::Gospels, 16},
    {"Lu", "Luke", G, BG::Gospels, 24},
    {"Joh", "John", G, BG::Gospels, 21},
    {"Ac", "Acts", G, BG::Acts, 28},
    {"Ro", "Romans", G, BG::Letters, 16},
    {"1Co", "1 Corinthians", G, BG::Letters, 16},
    {"2Co", "2 Corinthians", G, BG::Letters, 13},
    {"Ga", "Galatians", G, BG::Letters, 6},
    {"Eph", "Ephesians", G, BG::Letters, 6},
    {"Php", "Philippians", G, BG::Letters, 4},
    {"Col", "Colossians", G, BG::Letters, 4},
    {"1Th", "1 Thessalonians", G, BG::Letters, 5},
    {"2Th", "2 Thessalonians", G, BG::Letters, 3},
    {"1Ti", "1 Timothy", G, BG::Letters, 6},
    {"2Ti", "2 Timothy", G, BG::Letters, 4},
    {"Tit", "Titus", G, BG::Letters, 3},
    {"Phm", "Philemon", G, BG::Letters, 1},
    {"Heb", "Hebrews", G, BG::Letters, 13},
    {"Jas", "James", G, BG::Letters, 5},
    {"1Pe", "1 Peter", G, BG::Letters, 5},
    {"2Pe", "2 Peter", G, BG::Letters, 3},
    {"1Jo", "1 John", G, BG::Letters, 5},
    {"2Jo", "2 John", G, BG::Letters, 1},
    {"3Jo", "3 John", G, BG::Letters, 1},
    {"Jude", "Jude", G, BG::Letters, 1},
    {"Re", "Revelation", G, BG::Revelation, 22},
};

constexpr int HEBREW_ARAMAIC_BOOKS = 39;

struct ChapterSlots {
  uint16_t first[BOOK_COUNT];
};

constexpr ChapterSlots makeChapterSlots() {
  ChapterSlots slots{};
  int total = 0;
  for (int i = 0; i < BOOK_COUNT; ++i) {
    slots.first[i] = static_cast<uint16_t>(total);
    total += BOOKS[i].chapterCount;
  }
  return slots;
}

constexpr ChapterSlots CHAPTER_SLOTS = makeChapterSlots();

constexpr int totalChapters() {
  int total = 0;
  for (const auto& book : BOOKS) total += book.chapterCount;
  return total;
}
static_assert(totalChapters() == CHAPTER_COUNT);
static_assert(BOOKS[HEBREW_ARAMAIC_BOOKS].section == G && BOOKS[HEBREW_ARAMAIC_BOOKS - 1].section == H);

}  // namespace

bool isBiblePath(const std::string_view path) {
  const std::string_view bible = BIBLE_PATH;
  if (path.size() != bible.size()) return false;
  for (size_t i = 0; i < path.size(); ++i) {
    const auto lower = [](const char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; };
    if (lower(path[i]) != lower(bible[i])) return false;
  }
  return true;
}

const BookInfo& bookInfo(const int book) { return BOOKS[book]; }

int firstBookOf(const Section section) { return section == H ? 0 : HEBREW_ARAMAIC_BOOKS; }

int bookCountOf(const Section section) {
  return section == H ? HEBREW_ARAMAIC_BOOKS : BOOK_COUNT - HEBREW_ARAMAIC_BOOKS;
}

int firstChapterSlot(const int book) { return CHAPTER_SLOTS.first[book]; }

Shade shadeOf(const BookGroup group) {
  switch (group) {
    case BG::History:
    case BG::Acts:
      return Shade::Light;
    case BG::Poetry:
    case BG::Letters:
      return Shade::Medium;
    default:
      return Shade::Dark;
  }
}

}  // namespace bible
