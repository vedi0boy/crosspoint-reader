#include "BibleIndexFile.h"

#include <HalStorage.h>
#include <Logging.h>
#include <Memory.h>
#include <Serialization.h>

#include <algorithm>

namespace bible {
namespace {
constexpr int CHUNK = 64;  // values staged per file read/write, 128 bytes of stack
}  // namespace

bool saveBibleIndex(const std::string& path, const BibleIndex& index, const uint32_t sourceSize) {
  HalFile file;
  if (!Storage.openFileForWrite("BIB", path, file)) {
    LOG_ERR("BIB", "Could not open %s for write", path.c_str());
    return false;
  }
  bool ok = serialization::tryWritePod(file, BIBLE_INDEX_VERSION) && serialization::tryWritePod(file, sourceSize) &&
            serialization::tryWritePod(file, static_cast<uint16_t>(CHAPTER_COUNT));
  uint16_t chunk[CHUNK];
  for (int slot = 0; ok && slot < CHAPTER_COUNT; slot += CHUNK) {
    const int count = std::min(CHUNK, CHAPTER_COUNT - slot);
    for (int i = 0; i < count; ++i) chunk[i] = static_cast<uint16_t>(index.spineAtSlot(slot + i));
    const size_t bytes = count * sizeof(uint16_t);
    ok = file.write(reinterpret_cast<const uint8_t*>(chunk), bytes) == bytes;
  }
  if (!ok) {
    LOG_ERR("BIB", "Short write to %s", path.c_str());
    file.close();
    Storage.remove(path.c_str());
  }
  return ok;
}

std::unique_ptr<BibleIndex> loadBibleIndex(const std::string& path, const uint32_t sourceSize) {
  HalFile file;
  if (!Storage.openFileForRead("BIB", path, file)) return nullptr;
  uint8_t version = 0;
  uint32_t storedSourceSize = 0;
  uint16_t count = 0;
  if (!serialization::tryReadPod(file, version) || !serialization::tryReadPod(file, storedSourceSize) ||
      !serialization::tryReadPod(file, count) || version != BIBLE_INDEX_VERSION || storedSourceSize != sourceSize ||
      count != CHAPTER_COUNT || file.available() != static_cast<int>(CHAPTER_COUNT * sizeof(uint16_t))) {
    LOG_DBG("BIB", "Stale or invalid index %s", path.c_str());
    return nullptr;
  }
  auto index = makeUniqueNoThrow<BibleIndex>();
  if (!index) {
    LOG_ERR("BIB", "OOM: index (%u bytes)", static_cast<unsigned>(sizeof(BibleIndex)));
    return nullptr;
  }
  uint16_t chunk[CHUNK];
  int previous = -1;
  for (int slot = 0; slot < CHAPTER_COUNT; slot += CHUNK) {
    const int n = std::min(CHUNK, CHAPTER_COUNT - slot);
    const size_t bytes = n * sizeof(uint16_t);
    if (static_cast<size_t>(file.read(reinterpret_cast<uint8_t*>(chunk), bytes)) != bytes) {
      LOG_ERR("BIB", "Short read from %s", path.c_str());
      return nullptr;
    }
    for (int i = 0; i < n; ++i) {
      if (chunk[i] <= previous) {
        LOG_ERR("BIB", "Corrupt index %s", path.c_str());
        return nullptr;
      }
      previous = chunk[i];
      index->setSpineAtSlot(slot + i, chunk[i]);
    }
  }
  return index;
}

}  // namespace bible
