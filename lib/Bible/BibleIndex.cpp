#include "BibleIndex.h"

#include <Logging.h>
#include <Memory.h>
#include <XmlParserUtils.h>
#include <expat.h>

#include <algorithm>
#include <cstring>
#include <string_view>

namespace bible {
namespace {

constexpr std::string_view BOOK_NAV_FILE = "biblebooknav.xhtml";
constexpr std::string_view CHAPTER_NAV_PREFIX = "biblechapternav";
constexpr uint16_t UNSET = 0xFFFF;

std::string_view withoutFragment(const std::string_view href) { return href.substr(0, href.find('#')); }

std::string_view fileName(const std::string_view href) {
  const std::string_view path = withoutFragment(href);
  const size_t slash = path.find_last_of('/');
  return slash == std::string_view::npos ? path : path.substr(slash + 1);
}

uint32_t nameHash(const std::string_view name) {
  uint32_t hash = 2166136261u;
  for (const char c : name) {
    hash ^= static_cast<uint8_t>(c);
    hash *= 16777619u;
  }
  return hash;
}

// Streams an XHTML page through expat and reports each <a href> in document order.
class NavLinkParser final : public Print {
 public:
  using LinkFn = void (*)(void* context, const char* href);

  NavLinkParser(const LinkFn onLink, void* context) : onLink(onLink), context(context) {}
  ~NavLinkParser() override { destroyXmlParser(parser); }
  NavLinkParser(const NavLinkParser&) = delete;
  NavLinkParser& operator=(const NavLinkParser&) = delete;

  bool begin() {
    parser = XML_ParserCreate(nullptr);
    if (!parser) return false;
    XML_SetUserData(parser, this);
    XML_SetStartElementHandler(parser, startElement);
    return true;
  }

  size_t write(const uint8_t byte) override { return write(&byte, 1); }

  size_t write(const uint8_t* data, const size_t size) override {
    if (!parser) return 0;
    if (XML_Parse(parser, reinterpret_cast<const char*>(data), static_cast<int>(size), XML_FALSE) == XML_STATUS_ERROR) {
      LOG_ERR("BIB", "Nav page parse error: %s", XML_ErrorString(XML_GetErrorCode(parser)));
      destroyXmlParser(parser);
      return 0;
    }
    return size;
  }

  bool finish() {
    if (!parser) return false;
    const bool ok = XML_Parse(parser, nullptr, 0, XML_TRUE) != XML_STATUS_ERROR;
    if (!ok) {
      LOG_ERR("BIB", "Nav page parse error: %s", XML_ErrorString(XML_GetErrorCode(parser)));
    }
    destroyXmlParser(parser);
    return ok;
  }

 private:
  static void XMLCALL startElement(void* userData, const XML_Char* name, const XML_Char** atts) {
    if (!xmlLocalNameEquals(name, "a")) return;
    auto* self = static_cast<NavLinkParser*>(userData);
    for (int i = 0; atts[i]; i += 2) {
      if (std::strcmp(atts[i], "href") == 0) {
        self->onLink(self->context, atts[i + 1]);
        return;
      }
    }
  }

  LinkFn onLink;
  void* context;
  XML_Parser parser = nullptr;
};

bool parseNavPage(const BibleSource& source, const std::string& href, const NavLinkParser::LinkFn onLink,
                  void* context) {
  NavLinkParser parser(onLink, context);
  if (!parser.begin()) {
    LOG_ERR("BIB", "OOM: nav page parser");
    return false;
  }
  if (!source.readItem(href, parser) || !parser.finish()) {
    LOG_ERR("BIB", "Could not read nav page %s", href.c_str());
    return false;
  }
  return true;
}

struct BookLinks {
  std::string links[BOOK_COUNT];
  int count = 0;
};

struct ChapterTarget {
  uint32_t hash;
  uint16_t slot;
};

struct ChapterLinks {
  ChapterTarget* targets;
  int firstSlot;
  int expected;
  int count = 0;
};

bool findBookNav(const BibleSource& source, std::string& href) {
  for (int i = 0; i < source.spineCount(); ++i) {
    if (!source.spineHref(i, href)) return false;
    if (fileName(href) == BOOK_NAV_FILE) return true;
  }
  return false;
}

}  // namespace

BibleIndex::Place BibleIndex::locate(const int spineIndex) const {
  int book = 0;
  while (book + 1 < BOOK_COUNT && spineIndex >= spine[firstChapterSlot(book + 1)]) ++book;
  const uint16_t* const first = spine + firstChapterSlot(book);
  const uint16_t* const last = first + bookInfo(book).chapterCount;
  const uint16_t* const found = std::lower_bound(first, last, spineIndex);
  const int chapter = found != last && *found == spineIndex ? static_cast<int>(found - first) + 1 : 0;
  return {book, chapter};
}

std::unique_ptr<BibleIndex> buildBibleIndex(const BibleSource& source) {
  std::string bookNavHref;
  if (!findBookNav(source, bookNavHref)) {
    LOG_ERR("BIB", "No %s in spine", BOOK_NAV_FILE.data());
    return nullptr;
  }
  const std::string baseDir = bookNavHref.substr(0, bookNavHref.find_last_of('/') + 1);

  // Cold path: 66 short hrefs, freed before the chapter pages are read.
  auto books = makeUniqueNoThrow<BookLinks>();
  // 1189 x 8 bytes; sorted for one binary-searched pass over the spine.
  auto targets = makeUniqueNoThrow<ChapterTarget[]>(CHAPTER_COUNT);
  auto index = makeUniqueNoThrow<BibleIndex>();
  if (!books || !targets || !index) {
    LOG_ERR("BIB", "OOM: index build (%u bytes)",
            static_cast<unsigned>(sizeof(BookLinks) + CHAPTER_COUNT * sizeof(ChapterTarget) + sizeof(BibleIndex)));
    return nullptr;
  }

  const auto onBookLink = [](void* context, const char* href) {
    auto& links = *static_cast<BookLinks*>(context);
    if (links.count < BOOK_COUNT) links.links[links.count] = href;
    ++links.count;
  };
  if (!parseNavPage(source, bookNavHref, onBookLink, books.get())) return nullptr;
  if (books->count != BOOK_COUNT) {
    LOG_ERR("BIB", "Book nav has %d links, expected %d", books->count, BOOK_COUNT);
    return nullptr;
  }

  const auto onChapterLink = [](void* context, const char* href) {
    auto& links = *static_cast<ChapterLinks*>(context);
    if (fileName(href) == BOOK_NAV_FILE) return;
    if (links.count < links.expected) {
      const int slot = links.firstSlot + links.count;
      links.targets[slot] = {nameHash(fileName(href)), static_cast<uint16_t>(slot)};
    }
    ++links.count;
  };
  for (int book = 0; book < BOOK_COUNT; ++book) {
    const std::string& link = books->links[book];
    const int chapters = bookInfo(book).chapterCount;
    const int firstSlot = firstChapterSlot(book);
    if (fileName(link).substr(0, CHAPTER_NAV_PREFIX.size()) != CHAPTER_NAV_PREFIX) {
      if (chapters != 1) {
        LOG_ERR("BIB", "%s links to a chapter but has %d chapters", bookInfo(book).name, chapters);
        return nullptr;
      }
      targets[firstSlot] = {nameHash(fileName(link)), static_cast<uint16_t>(firstSlot)};
      continue;
    }
    ChapterLinks chapterLinks{targets.get(), firstSlot, chapters};
    if (!parseNavPage(source, baseDir + std::string(withoutFragment(link)), onChapterLink, &chapterLinks)) {
      return nullptr;
    }
    if (chapterLinks.count != chapters) {
      LOG_ERR("BIB", "%s has %d chapter links, expected %d", bookInfo(book).name, chapterLinks.count, chapters);
      return nullptr;
    }
  }
  books.reset();

  ChapterTarget* const begin = targets.get();
  ChapterTarget* const end = begin + CHAPTER_COUNT;
  std::sort(begin, end, [](const ChapterTarget& a, const ChapterTarget& b) { return a.hash < b.hash; });
  if (std::adjacent_find(begin, end, [](const ChapterTarget& a, const ChapterTarget& b) { return a.hash == b.hash; }) !=
      end) {
    LOG_ERR("BIB", "Duplicate chapter link");
    return nullptr;
  }

  for (int slot = 0; slot < CHAPTER_COUNT; ++slot) index->setSpineAtSlot(slot, UNSET);
  std::string href;
  for (int i = 0; i < source.spineCount(); ++i) {
    if (!source.spineHref(i, href)) {
      LOG_ERR("BIB", "Could not read spine item %d", i);
      return nullptr;
    }
    const uint32_t hash = nameHash(fileName(href));
    const ChapterTarget* const found = std::lower_bound(
        begin, end, hash, [](const ChapterTarget& target, const uint32_t value) { return target.hash < value; });
    if (found == end || found->hash != hash) continue;
    if (i >= UNSET || index->spineAtSlot(found->slot) != UNSET) {
      LOG_ERR("BIB", "Spine item %d cannot be a chapter", i);
      return nullptr;
    }
    index->setSpineAtSlot(found->slot, static_cast<uint16_t>(i));
  }

  // Chapters must all exist and follow the spine in Bible order.
  int previous = -1;
  for (int slot = 0; slot < CHAPTER_COUNT; ++slot) {
    const int spine = index->spineAtSlot(slot);
    if (spine == UNSET || spine <= previous) {
      LOG_ERR("BIB", "Chapter slot %d missing or out of order", slot);
      return nullptr;
    }
    previous = spine;
  }
  return index;
}

}  // namespace bible
