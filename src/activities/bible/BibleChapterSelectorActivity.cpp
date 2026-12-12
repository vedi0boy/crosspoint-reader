#include "BibleChapterSelectorActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>
#include <Memory.h>

#include <algorithm>
#include <cstdio>

#include "BibleAccess.h"
#include "BibleBookSelectorActivity.h"
#include "BibleTiles.h"
#include "MappedInputManager.h"
#include "components/UITheme.h"
#include "fontIds.h"

namespace {
constexpr int MAX_DIGIT_TILE = 120;
constexpr int ARROW_HEIGHT = 14;
constexpr int ARROW_GAP = 8;
constexpr int PENDING_BORDER = 2;

int startChapter(const bible::BibleIndex& index, const int book) {
  const auto place = bible::currentPlace(index);
  return place.book == book && place.chapter > 0 ? place.chapter : 1;
}

void drawArrow(const GfxRenderer& renderer, const int centerX, const int baseY, const bool up) {
  const int tipY = up ? baseY - ARROW_HEIGHT : baseY + ARROW_HEIGHT;
  const int xs[] = {centerX - ARROW_HEIGHT, centerX + ARROW_HEIGHT, centerX};
  const int ys[] = {baseY, baseY, tipY};
  renderer.fillPolygon(xs, ys, 3, true);
}
}  // namespace

BibleChapterSelectorActivity::BibleChapterSelectorActivity(GfxRenderer& renderer, MappedInputManager& mappedInput,
                                                           std::unique_ptr<bible::BibleIndex> index, const int book)
    : Activity("BibleChapters", renderer, mappedInput),
      index(std::move(index)),
      book(book),
      picker(bible::bookInfo(book).chapterCount, startChapter(*this->index, book)) {}

void BibleChapterSelectorActivity::onEnter() {
  Activity::onEnter();
  requestUpdate();
}

void BibleChapterSelectorActivity::handleOutcome() {
  using Outcome = bible::ChapterDigitPicker::Outcome;
  if (picker.outcome() == Outcome::OpenChapter) {
    if (bible::openChapter(*index, book, picker.chapter())) return;
  } else if (picker.outcome() == Outcome::ExitToBookSelector) {
    auto books = makeUniqueNoThrow<BibleBookSelectorActivity>(renderer, mappedInput, std::move(index),
                                                              bible::bookInfo(book).section, book);
    if (books) {
      activityManager.replaceActivity(std::move(books));
      return;
    }
    LOG_ERR("BIB", "OOM: Book Selector");
  }
  // Still here after a failed exit: start editing again so the buttons keep working.
  if (picker.outcome() != Outcome::Editing)
    picker = bible::ChapterDigitPicker(bible::bookInfo(book).chapterCount, picker.chapter());
  requestUpdate();
}

void BibleChapterSelectorActivity::loop() {
  if (!index) return;
  buttonNavigator.onPressAndContinuous({MappedInputManager::Button::Up}, [this] {
    picker.up();
    requestUpdate();
  });
  buttonNavigator.onPressAndContinuous({MappedInputManager::Button::Down}, [this] {
    picker.down();
    requestUpdate();
  });
  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    picker.confirm();
    handleOutcome();
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    picker.back();
    handleOutcome();
  }
}

void BibleChapterSelectorActivity::drawDigit(const Rect& tile, const int digitIndex) const {
  using DigitState = bible::ChapterDigitPicker::DigitState;
  const DigitState state = picker.state(digitIndex);
  bool whiteText = true;
  switch (state) {
    case DigitState::Focused:
      renderer.fillRect(tile.x, tile.y, tile.width, tile.height, true);
      drawArrow(renderer, tile.x + tile.width / 2, tile.y - ARROW_GAP, true);
      drawArrow(renderer, tile.x + tile.width / 2, tile.y + tile.height + ARROW_GAP, false);
      break;
    case DigitState::Confirmed:
      renderer.fillRectDither(tile.x, tile.y, tile.width, tile.height, Color::DarkGray);
      break;
    case DigitState::Pending:
      renderer.drawRect(tile.x, tile.y, tile.width, tile.height, PENDING_BORDER, true);
      whiteText = false;
      break;
  }
  const char text[2] = {static_cast<char>('0' + picker.digit(digitIndex)), '\0'};
  const int textX = tile.x + (tile.width - renderer.getTextWidth(UI_12_FONT_ID, text, EpdFontFamily::BOLD)) / 2;
  const int textY = tile.y + (tile.height - renderer.getLineHeight(UI_12_FONT_ID)) / 2;
  renderer.drawText(UI_12_FONT_ID, textX, textY, text, !whiteText, EpdFontFamily::BOLD);
}

void BibleChapterSelectorActivity::render(RenderLock&&) {
  renderer.clearScreen();
  bible_tiles::drawHeader(renderer, bible::bookInfo(book).name);

  const Rect area = bible_tiles::contentArea(renderer);
  const int digits = picker.digitCount();
  const int lineHeight = renderer.getLineHeight(UI_12_FONT_ID);
  const int tile =
      std::min({MAX_DIGIT_TILE, area.width / 5, area.height - 2 * (ARROW_HEIGHT + ARROW_GAP) - 2 * lineHeight});
  const int rowWidth = digits * tile + (digits - 1) * bible_tiles::GAP * 2;
  const int rowX = area.x + (area.width - rowWidth) / 2;
  const int rowY = area.y + ARROW_HEIGHT + ARROW_GAP;
  for (int i = 0; i < digits; ++i) {
    drawDigit(Rect{rowX + i * (tile + bible_tiles::GAP * 2), rowY, tile, tile}, i);
  }

  char summary[48];
  snprintf(summary, sizeof(summary), tr(STR_BIBLE_CHAPTER_OF), picker.chapter(), bible::bookInfo(book).chapterCount);
  renderer.drawCenteredText(UI_12_FONT_ID, rowY + tile + ARROW_HEIGHT + 2 * ARROW_GAP + lineHeight / 2, summary);

  const auto labels = mappedInput.mapLabels(tr(STR_BACK), tr(STR_SELECT), "", "");
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  GUI.drawSideButtonHints(renderer, "+", "-");
  renderer.displayBuffer();
}
