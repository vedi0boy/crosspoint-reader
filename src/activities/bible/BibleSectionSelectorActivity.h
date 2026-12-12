#pragma once

#include <BibleIndex.h>

#include <memory>

#include "activities/Activity.h"
#include "util/ButtonNavigator.h"

class BibleSectionSelectorActivity final : public Activity {
  std::unique_ptr<bible::BibleIndex> index;
  ButtonNavigator buttonNavigator;
  // Negative: start on the Section being read.
  int selected;

 public:
  // With no index, it is loaded or built on entry; failure returns Home with a message.
  explicit BibleSectionSelectorActivity(GfxRenderer& renderer, MappedInputManager& mappedInput,
                                        std::unique_ptr<bible::BibleIndex> index = nullptr, int initialSection = -1)
      : Activity("BibleSections", renderer, mappedInput), index(std::move(index)), selected(initialSection) {}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
};
