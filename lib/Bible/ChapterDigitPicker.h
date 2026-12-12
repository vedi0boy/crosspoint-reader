#pragma once

#include <cstdint>

namespace bible {

// Chapter Selector state: the chapter number is set one digit at a time, left
// to right. Each digit's range depends on the digits before it, so the shown
// number is always a real chapter (1..chapterCount).
class ChapterDigitPicker {
 public:
  static constexpr int MAX_DIGITS = 3;
  static constexpr int POWERS[MAX_DIGITS + 1] = {1, 10, 100, 1000};
  enum class DigitState : uint8_t { Confirmed, Focused, Pending };
  enum class Outcome : uint8_t { Editing, ExitToBookSelector, OpenChapter };

  ChapterDigitPicker(int chapterCount, int startChapter);

  void up();
  void down();
  void confirm();
  void back();

  int digitCount() const { return count; }
  int digit(int index) const { return digits[index]; }
  int focusedDigit() const { return focused; }
  DigitState state(int index) const;
  int chapter() const;
  Outcome outcome() const { return result; }

 private:
  struct Range {
    int low;
    int high;
  };
  Range rangeOf(int index) const;
  void step(int delta);
  void clampFrom(int index);

  int chapterCount;
  int count = 1;
  int focused = 0;
  uint8_t digits[MAX_DIGITS]{};
  Outcome result = Outcome::Editing;
};

}  // namespace bible
