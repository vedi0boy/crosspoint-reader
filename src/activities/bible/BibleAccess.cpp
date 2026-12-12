#include "BibleAccess.h"

#include <BibleIndexFile.h>
#include <Epub.h>
#include <GfxRenderer.h>
#include <HalStorage.h>
#include <I18n.h>
#include <Logging.h>
#include <Memory.h>

#include "activities/ActivityManager.h"
#include "activities/reader/EpubReaderUtils.h"
#include "components/UITheme.h"

namespace bible {
namespace {

constexpr const char* CACHE_DIR = "/.crosspoint";
constexpr size_t NAV_READ_CHUNK = 1024;
constexpr size_t NAME_BUFFER = 128;

class EpubBibleSource final : public BibleSource {
 public:
  explicit EpubBibleSource(const Epub& epub) : epub(epub) {}
  int spineCount() const override { return epub.getSpineItemsCount(); }
  bool spineHref(const int index, std::string& href) const override {
    href = epub.getSpineItem(index).href;
    return !href.empty();
  }
  bool readItem(const std::string& href, Print& out) const override {
    return epub.readItemContentsToStream(href, out, NAV_READ_CHUNK);
  }

 private:
  const Epub& epub;
};

// The Bible's path spelled as on the card, as Browse Files and Recents see it, so
// every way of opening it shares one book cache. Empty when there is no Bible.
std::string findBiblePath() {
  HalFile root = Storage.open("/");
  if (!root || !root.isDirectory()) return {};
  char name[NAME_BUFFER];
  for (HalFile folder = root.openNextFile(); folder; folder = root.openNextFile()) {
    if (!folder.isDirectory()) continue;
    folder.getName(name, sizeof(name));
    const std::string folderPath = std::string("/") + name + "/";
    // Only list the folder that can hold the Bible (any capitalization of "jw").
    if (!isBiblePath(folderPath + "nwt_E.epub")) continue;
    for (HalFile file = folder.openNextFile(); file; file = folder.openNextFile()) {
      file.getName(name, sizeof(name));
      std::string path = folderPath + name;
      if (!file.isDirectory() && isBiblePath(path)) return path;
    }
  }
  return {};
}

uint32_t fileSize(const std::string& path) {
  HalFile file;
  if (!Storage.openFileForRead("BIB", path, file)) return 0;
  return static_cast<uint32_t>(file.fileSize());
}

std::unique_ptr<Epub> openBibleEpub(const std::string& path) {
  auto epub = makeUniqueNoThrow<Epub>(path, CACHE_DIR);
  if (!epub) LOG_ERR("BIB", "OOM: Epub (%u bytes)", static_cast<unsigned>(sizeof(Epub)));
  return epub;
}

// Saved spine index from the reader's progress.bin, or -1 when there is none.
int savedSpineIndex(const std::string& cachePath) {
  HalFile file;
  if (!Storage.openFileForRead("BIB", cachePath + "/progress.bin", file)) return -1;
  uint8_t data[2];
  if (file.read(data, sizeof(data)) != static_cast<int>(sizeof(data))) return -1;
  return data[0] | (data[1] << 8);
}

}  // namespace

bool bibleExists() { return !findBiblePath().empty(); }

std::unique_ptr<BibleIndex> openIndex(const GfxRenderer& renderer, OpenResult& result) {
  result = OpenResult::IndexFailed;
  const std::string path = findBiblePath();
  if (path.empty()) {
    result = OpenResult::Missing;
    return nullptr;
  }
  auto epub = openBibleEpub(path);
  if (!epub) return nullptr;
  const uint32_t sourceSize = fileSize(path);
  const std::string indexPath = epub->getCachePath() + BIBLE_INDEX_FILE;
  if (auto index = loadBibleIndex(indexPath, sourceSize)) {
    result = OpenResult::Ready;
    return index;
  }

  GUI.drawPopup(renderer, tr(STR_BIBLE_INDEXING));
  // Also builds the reader's metadata cache, so the first chapter opens faster.
  if (!epub->load(true, true)) {
    LOG_ERR("BIB", "Could not load %s", path.c_str());
    return nullptr;
  }
  auto index = buildBibleIndex(EpubBibleSource(*epub));
  if (!index) return nullptr;
  epub->setupCacheDir();
  if (!saveBibleIndex(indexPath, *index, sourceSize)) {
    LOG_ERR("BIB", "Could not save %s; it is rebuilt next time", indexPath.c_str());
  }
  result = OpenResult::Ready;
  return index;
}

BibleIndex::Place currentPlace(const BibleIndex& index) {
  const std::string path = findBiblePath();
  const auto epub = path.empty() ? nullptr : openBibleEpub(path);
  const int spineIndex = epub ? savedSpineIndex(epub->getCachePath()) : -1;
  return spineIndex < 0 ? BibleIndex::Place{0, 0} : index.locate(spineIndex);
}

bool openChapter(const BibleIndex& index, const int book, const int chapter) {
  const std::string path = findBiblePath();
  if (path.empty()) {
    LOG_ERR("BIB", "Bible not found on the card");
    return false;
  }
  auto epub = openBibleEpub(path);
  if (!epub) return false;
  epub->setupCacheDir();
  // Page count 0 tells the reader the page needs no rescaling to a new layout.
  if (!EpubReaderUtils::saveProgress(*epub, index.spineIndex(book, chapter), 0, 0)) {
    LOG_ERR("BIB", "Could not save chapter position");
    return false;
  }
  activityManager.goToReader(path);
  return true;
}

}  // namespace bible
