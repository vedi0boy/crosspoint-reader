#pragma once

#include <BibleCatalog.h>

#include "components/themes/BaseTheme.h"

class GfxRenderer;
class MappedInputManager;

// Fixed tile look shared by the Bible screens, independent of the home theme.
namespace bible_tiles {

inline constexpr int GAP = 4;

// Area between the header band and the button hints.
Rect contentArea(const GfxRenderer& renderer);
void drawHeader(const GfxRenderer& renderer, const char* title);
const char* sectionTitle(bible::Section section);
void drawTile(const GfxRenderer& renderer, const Rect& rect, const char* label, bible::Shade shade, bool selected);

}  // namespace bible_tiles
