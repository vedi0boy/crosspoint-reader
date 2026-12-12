#pragma once

#include <BibleIndex.h>
#include <ChapterDigitPicker.h>

#include <memory>

#include "activities/Activity.h"
#include "util/ButtonNavigator.h"

struct Rect;

class BibleChapterSelectorActivity final : public Activity {
  std::unique_ptr<bible::BibleIndex> index;
  ButtonNavigator buttonNavigator;
  const int book;
  bible::ChapterDigitPicker picker;

  void handleOutcome();
  void drawDigit(const Rect& tile, int digitIndex) const;

 public:
  explicit BibleChapterSelectorActivity(GfxRenderer& renderer, MappedInputManager& mappedInput,
                                        std::unique_ptr<bible::BibleIndex> index, int book);
  void loop() override;
  void onEnter() override;
  void render(RenderLock&&) override;
};
