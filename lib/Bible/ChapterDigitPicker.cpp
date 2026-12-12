#include "ChapterDigitPicker.h"

#include <algorithm>

namespace bible {

ChapterDigitPicker::ChapterDigitPicker(const int chapterCount, const int startChapter)
    : chapterCount(std::clamp(chapterCount, 1, 999)) {
  while (count < MAX_DIGITS && this->chapterCount >= POWERS[count]) ++count;
  int value = std::clamp(startChapter, 1, this->chapterCount);
  for (int i = count - 1; i >= 0; --i) {
    digits[i] = static_cast<uint8_t>(value % 10);
    value /= 10;
  }
}

ChapterDigitPicker::Range ChapterDigitPicker::rangeOf(const int index) const {
  int prefix = 0;
  for (int i = 0; i < index; ++i) prefix = prefix * 10 + digits[i];
  const int place = POWERS[count - 1 - index];
  // A value is allowed while some completion of it lies in 1..chapterCount.
  const int low = prefix == 0 && place == 1 ? 1 : 0;
  const int high = std::min(9, chapterCount / place - prefix * 10);
  return {low, high};
}

void ChapterDigitPicker::clampFrom(const int index) {
  for (int i = index; i < count; ++i) {
    const Range range = rangeOf(i);
    digits[i] = static_cast<uint8_t>(std::clamp<int>(digits[i], range.low, range.high));
  }
}

void ChapterDigitPicker::step(const int delta) {
  if (result != Outcome::Editing) return;
  const Range range = rangeOf(focused);
  const int span = range.high - range.low + 1;
  digits[focused] = static_cast<uint8_t>(range.low + (digits[focused] - range.low + delta + span) % span);
  clampFrom(focused + 1);
}

void ChapterDigitPicker::up() { step(1); }

void ChapterDigitPicker::down() { step(-1); }

void ChapterDigitPicker::confirm() {
  if (result != Outcome::Editing) return;
  if (focused + 1 < count) {
    ++focused;
  } else {
    result = Outcome::OpenChapter;
  }
}

void ChapterDigitPicker::back() {
  if (result != Outcome::Editing) return;
  if (focused > 0) {
    --focused;
  } else {
    result = Outcome::ExitToBookSelector;
  }
}

ChapterDigitPicker::DigitState ChapterDigitPicker::state(const int index) const {
  if (index < focused) return DigitState::Confirmed;
  return index == focused ? DigitState::Focused : DigitState::Pending;
}

int ChapterDigitPicker::chapter() const {
  int value = 0;
  for (int i = 0; i < count; ++i) value = value * 10 + digits[i];
  return value;
}

}  // namespace bible
