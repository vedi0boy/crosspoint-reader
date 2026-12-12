#include "BibleBackRoute.h"

#include "BibleCatalog.h"

namespace bible {

BackDestination readerBackDestination(const std::string_view bookPath, const bool longPress,
                                      const bool backShortToFileBrowser) {
  const bool homePress = longPress == backShortToFileBrowser;
  if (isBiblePath(bookPath)) return homePress ? BackDestination::BibleSections : BackDestination::Home;
  return homePress ? BackDestination::Home : BackDestination::FileBrowser;
}

}  // namespace bible
