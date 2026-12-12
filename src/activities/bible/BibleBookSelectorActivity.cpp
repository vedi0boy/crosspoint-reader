#include "BibleBookSelectorActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>
#include <Memory.h>

#include <algorithm>

#include "BibleAccess.h"
#include "BibleChapterSelectorActivity.h"
#include "BibleSectionSelectorActivity.h"
#include "BibleTiles.h"
#include "MappedInputManager.h"
#include "components/UITheme.h"

BibleBookSelectorActivity::BibleBookSelectorActivity(GfxRenderer& renderer, MappedInputManager& mappedInput,
                                                     std::unique_ptr<bible::BibleIndex> index,
                                                     const bible::Section section, const int initialBook)
    : Activity("BibleBooks", renderer, mappedInput),
      index(std::move(index)),
      section(section),
      firstBook(bible::firstBookOf(section)),
      bookCount(bible::bookCountOf(section)),
      selected(initialBook < 0 ? -1 : initialBook - firstBook) {}

void BibleBookSelectorActivity::onEnter() {
  Activity::onEnter();
  if (selected < 0 || selected >= bookCount) {
    const int book = bible::currentPlace(*index).book;
    selected = book >= firstBook && book < firstBook + bookCount ? book - firstBook : 0;
  }
  requestUpdate();
}

void BibleBookSelectorActivity::moveColumn(const int delta) {
  const int rowStart = selected / COLUMNS * COLUMNS;
  const int rowLength = std::min(COLUMNS, bookCount - rowStart);
  selected = rowStart + (selected - rowStart + delta + rowLength) % rowLength;
}

void BibleBookSelectorActivity::moveRow(const int delta) {
  const int rows = (bookCount + COLUMNS - 1) / COLUMNS;
  const auto rowLength = [this](const int row) { return std::min(COLUMNS, bookCount - row * COLUMNS); };
  const int row = selected / COLUMNS;
  const int newRow = (row + delta + rows) % rows;
  // Same proportional column mapping as the on-screen keyboard for a short last row.
  const int column = (selected % COLUMNS) * rowLength(newRow) / rowLength(row);
  selected = newRow * COLUMNS + column;
}

void BibleBookSelectorActivity::openSelectedBook() {
  const int book = firstBook + selected;
  if (bible::bookInfo(book).chapterCount == 1) {
    bible::openChapter(*index, book, 1);
    return;
  }
  auto chapters = makeUniqueNoThrow<BibleChapterSelectorActivity>(renderer, mappedInput, std::move(index), book);
  if (!chapters) {
    LOG_ERR("BIB", "OOM: Chapter Selector");
    return;
  }
  activityManager.replaceActivity(std::move(chapters));
}

void BibleBookSelectorActivity::loop() {
  if (!index) return;  // handed to the next screen
  buttonNavigator.onPressAndContinuous({MappedInputManager::Button::Left}, [this] {
    moveColumn(-1);
    requestUpdate();
  });
  buttonNavigator.onPressAndContinuous({MappedInputManager::Button::Right}, [this] {
    moveColumn(1);
    requestUpdate();
  });
  if (mappedInput.wasReleased(MappedInputManager::Button::Up)) {
    moveRow(-1);
    requestUpdate();
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Down)) {
    moveRow(1);
    requestUpdate();
  }

  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    openSelectedBook();
    return;
  }

  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    auto sections = makeUniqueNoThrow<BibleSectionSelectorActivity>(renderer, mappedInput, std::move(index),
                                                                    static_cast<int>(section));
    if (!sections) {
      LOG_ERR("BIB", "OOM: Section Selector");
      return;
    }
    activityManager.replaceActivity(std::move(sections));
  }
}

void BibleBookSelectorActivity::render(RenderLock&&) {
  renderer.clearScreen();
  bible_tiles::drawHeader(renderer, bible_tiles::sectionTitle(section));

  const Rect area = bible_tiles::contentArea(renderer);
  const int rows = (bookCount + COLUMNS - 1) / COLUMNS;
  const int tileWidth = (area.width - (COLUMNS - 1) * bible_tiles::GAP) / COLUMNS;
  // Square tiles from the width, shrunk only if the rows would not fit.
  const int tileHeight = std::min(tileWidth, (area.height - (rows - 1) * bible_tiles::GAP) / rows);
  for (int i = 0; i < bookCount; ++i) {
    const auto& book = bible::bookInfo(firstBook + i);
    const Rect tile{area.x + (i % COLUMNS) * (tileWidth + bible_tiles::GAP),
                    area.y + (i / COLUMNS) * (tileHeight + bible_tiles::GAP), tileWidth, tileHeight};
    bible_tiles::drawTile(renderer, tile, book.abbreviation, bible::shadeOf(book.group), i == selected);
  }

  const auto labels = mappedInput.mapLabels(tr(STR_BACK), tr(STR_SELECT), tr(STR_DIR_LEFT), tr(STR_DIR_RIGHT));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  renderer.displayBuffer();
}
