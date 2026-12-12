#include "BibleSectionSelectorActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>
#include <Memory.h>

#include "BibleAccess.h"
#include "BibleBookSelectorActivity.h"
#include "BibleTiles.h"
#include "MappedInputManager.h"
#include "components/UITheme.h"

namespace {
constexpr int MAX_TILE_HEIGHT = 120;
}  // namespace

void BibleSectionSelectorActivity::onEnter() {
  Activity::onEnter();
  if (!index) {
    bible::OpenResult result;
    index = bible::openIndex(renderer, result);
    if (!index) {
      activityManager.goHome(HomeMenuItem::BIBLE, false,
                             result == bible::OpenResult::Missing ? tr(STR_BIBLE_MISSING) : tr(STR_BIBLE_INDEX_FAILED));
      return;
    }
  }
  if (selected < 0) {
    const auto place = bible::currentPlace(*index);
    selected = static_cast<int>(bible::bookInfo(place.book).section);
  }
  requestUpdate();
}

void BibleSectionSelectorActivity::loop() {
  if (!index) return;

  buttonNavigator.onNext([this] {
    selected = ButtonNavigator::nextIndex(selected, bible::SECTION_COUNT);
    requestUpdate();
  });
  buttonNavigator.onPrevious([this] {
    selected = ButtonNavigator::previousIndex(selected, bible::SECTION_COUNT);
    requestUpdate();
  });

  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    auto books = makeUniqueNoThrow<BibleBookSelectorActivity>(renderer, mappedInput, std::move(index),
                                                              static_cast<bible::Section>(selected));
    if (!books) {
      LOG_ERR("BIB", "OOM: Book Selector");
      return;
    }
    activityManager.replaceActivity(std::move(books));
    return;
  }

  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    onGoHome(HomeMenuItem::BIBLE);
  }
}

void BibleSectionSelectorActivity::render(RenderLock&&) {
  renderer.clearScreen();
  bible_tiles::drawHeader(renderer, tr(STR_BIBLE));

  const Rect area = bible_tiles::contentArea(renderer);
  const int tileHeight = std::min(MAX_TILE_HEIGHT, (area.height - bible_tiles::GAP) / bible::SECTION_COUNT);
  for (int section = 0; section < bible::SECTION_COUNT; ++section) {
    const Rect tile{area.x, area.y + section * (tileHeight + bible_tiles::GAP), area.width, tileHeight};
    bible_tiles::drawTile(renderer, tile, bible_tiles::sectionTitle(static_cast<bible::Section>(section)),
                          bible::Shade::Dark, section == selected);
  }

  const auto labels = mappedInput.mapLabels(tr(STR_HOME), tr(STR_SELECT), tr(STR_DIR_UP), tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  renderer.displayBuffer();
}
