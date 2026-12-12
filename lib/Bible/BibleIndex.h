#pragma once

#include <Print.h>

#include <cstdint>
#include <memory>
#include <string>

#include "BibleCatalog.h"

namespace bible {

// Bible Index: the spine index where each (Bible Book, Chapter) starts.
class BibleIndex {
 public:
  struct Place {
    int book;
    int chapter;  // 0 when the spine item is not Chapter text
  };

  // The last Bible Book starting at or before spineIndex; anything before Genesis is Genesis.
  Place locate(int spineIndex) const;
  // Chapter is 1-based. Callers pass a chapter that exists in the catalog.
  int spineIndex(int book, int chapter) const { return spine[firstChapterSlot(book) + chapter - 1]; }
  // Slots number all 1189 chapters in Bible order (see firstChapterSlot()).
  int spineAtSlot(int slot) const { return spine[slot]; }
  void setSpineAtSlot(int slot, uint16_t spineIndex) { spine[slot] = spineIndex; }

 private:
  uint16_t spine[CHAPTER_COUNT]{};
};

// The parts of the Bible EPUB the index is built from.
class BibleSource {
 public:
  virtual ~BibleSource() = default;
  virtual int spineCount() const = 0;
  virtual bool spineHref(int index, std::string& href) const = 0;
  virtual bool readItem(const std::string& href, Print& out) const = 0;
};

// Builds the index from the EPUB's own biblebooknav.xhtml and biblechapternav*.xhtml
// pages. Returns null when the pages are missing or do not match the catalog.
std::unique_ptr<BibleIndex> buildBibleIndex(const BibleSource& source);

}  // namespace bible
