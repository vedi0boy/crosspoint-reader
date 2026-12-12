#pragma once

#include <BibleIndex.h>

#include <cstdint>
#include <memory>

class GfxRenderer;

namespace bible {

enum class OpenResult : uint8_t { Ready, Missing, IndexFailed };

bool bibleExists();

// Loads the Bible Index from the Bible's book cache, or builds and saves it
// behind the "Indexing Bible…" popup when it is missing or stale.
std::unique_ptr<BibleIndex> openIndex(const GfxRenderer& renderer, OpenResult& result);

// Where the saved reading position is; Genesis when the Bible was never opened.
BibleIndex::Place currentPlace(const BibleIndex& index);

// Saves the Bible's reading position at the chapter's start, then opens the reader.
// Returns false, leaving the current screen up, when the position cannot be saved.
bool openChapter(const BibleIndex& index, int book, int chapter);

}  // namespace bible
