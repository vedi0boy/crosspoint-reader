#pragma once

#include <BibleIndex.h>

#include <memory>

#include "activities/Activity.h"
#include "util/ButtonNavigator.h"

class BibleBookSelectorActivity final : public Activity {
  static constexpr int COLUMNS = 5;

  std::unique_ptr<bible::BibleIndex> index;
  ButtonNavigator buttonNavigator;
  const bible::Section section;
  int firstBook;
  int bookCount;
  // Tile position within the Section; negative starts on the book being read.
  int selected;

  void moveColumn(int delta);
  void moveRow(int delta);
  void openSelectedBook();

 public:
  explicit BibleBookSelectorActivity(GfxRenderer& renderer, MappedInputManager& mappedInput,
                                     std::unique_ptr<bible::BibleIndex> index, bible::Section section,
                                     int initialBook = -1);
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
};
