#include "BibleTiles.h"

#include <GfxRenderer.h>
#include <I18n.h>

#include "components/UITheme.h"
#include "fontIds.h"

namespace bible_tiles {
namespace {
constexpr int SELECTED_BORDER = 4;
constexpr int LABEL_PADDING = 8;
}  // namespace

Rect contentArea(const GfxRenderer& renderer) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  const Rect safe = UITheme::getInstance().getScreenSafeArea(renderer, true, false);
  const int top = safe.y + metrics.topPadding + metrics.headerHeight + metrics.verticalSpacing;
  return Rect{safe.x + metrics.contentSidePadding, top, safe.width - 2 * metrics.contentSidePadding,
              safe.y + safe.height - top - metrics.verticalSpacing};
}

void drawHeader(const GfxRenderer& renderer, const char* title) {
  GUI.drawHeader(renderer, UITheme::getInstance().getHeaderRect(renderer, true, false), title);
}

const char* sectionTitle(const bible::Section section) {
  return section == bible::Section::HebrewAramaic ? tr(STR_BIBLE_HEBREW_ARAMAIC) : tr(STR_BIBLE_CHRISTIAN_GREEK);
}

void drawTile(const GfxRenderer& renderer, const Rect& rect, const char* label, const bible::Shade shade,
              const bool selected) {
  const bool lightTile = shade == bible::Shade::Light;
  switch (shade) {
    case bible::Shade::Dark:
      renderer.fillRect(rect.x, rect.y, rect.width, rect.height, true);
      break;
    case bible::Shade::Medium:
      renderer.fillRectDither(rect.x, rect.y, rect.width, rect.height, Color::DarkGray);
      break;
    case bible::Shade::Light:
      renderer.fillRectDither(rect.x, rect.y, rect.width, rect.height, Color::LightGray);
      break;
  }
  if (selected) {
    // Inverted ring inside a black outline, visible on every shade.
    renderer.drawRect(rect.x, rect.y, rect.width, rect.height, 1, true);
    renderer.drawRect(rect.x + 1, rect.y + 1, rect.width - 2, rect.height - 2, SELECTED_BORDER, lightTile);
  }
  const int textY = rect.y + (rect.height - renderer.getLineHeight(UI_12_FONT_ID)) / 2;
  const int inset = selected ? SELECTED_BORDER + LABEL_PADDING : LABEL_PADDING;
  renderer.drawText(UI_12_FONT_ID, rect.x + inset, textY, label, lightTile, EpdFontFamily::BOLD);
}

}  // namespace bible_tiles
