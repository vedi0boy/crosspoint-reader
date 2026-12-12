#include <gtest/gtest.h>

#include "BibleBackRoute.h"

using bible::BackDestination;
using bible::readerBackDestination;

namespace {
constexpr const char* OTHER_BOOK = "/books/novel.epub";
}  // namespace

TEST(BibleBackRoute, OtherBookKeepsDefaultRouting) {
  EXPECT_EQ(readerBackDestination(OTHER_BOOK, false, false), BackDestination::Home);
  EXPECT_EQ(readerBackDestination(OTHER_BOOK, true, false), BackDestination::FileBrowser);
  EXPECT_EQ(readerBackDestination(OTHER_BOOK, false, true), BackDestination::FileBrowser);
  EXPECT_EQ(readerBackDestination(OTHER_BOOK, true, true), BackDestination::Home);
}

TEST(BibleBackRoute, BibleSendsHomePressToSectionSelectorAndOtherPressHome) {
  EXPECT_EQ(readerBackDestination("/jw/nwt_E.epub", false, false), BackDestination::BibleSections);
  EXPECT_EQ(readerBackDestination("/jw/nwt_E.epub", true, false), BackDestination::Home);
}

TEST(BibleBackRoute, BibleIsMatchedWhateverTheLetterCase) {
  EXPECT_EQ(readerBackDestination("/JW/nwt_E.epub", false, false), BackDestination::BibleSections);
  EXPECT_EQ(readerBackDestination("/Jw/NWT_E.EPUB", true, true), BackDestination::BibleSections);
  EXPECT_EQ(readerBackDestination("/JW/nwt_E.epub", true, false), BackDestination::Home);
}

TEST(BibleBackRoute, SimilarPathsAreNotTheBible) {
  EXPECT_EQ(readerBackDestination("/jw/nwt_E.epub.bak", false, false), BackDestination::Home);
  EXPECT_EQ(readerBackDestination("/books/jw/nwt_E.epub", false, false), BackDestination::Home);
  EXPECT_EQ(readerBackDestination("/jw/nwt_F.epub", false, false), BackDestination::Home);
}

TEST(BibleBackRoute, BibleRespectsSwappedBackPresses) {
  EXPECT_EQ(readerBackDestination("/jw/nwt_E.epub", true, true), BackDestination::BibleSections);
  EXPECT_EQ(readerBackDestination("/jw/nwt_E.epub", false, true), BackDestination::Home);
}

// ---- Chapter Selector model ----

#include "ChapterDigitPicker.h"

using bible::ChapterDigitPicker;
using DigitState = ChapterDigitPicker::DigitState;
using Outcome = ChapterDigitPicker::Outcome;

namespace {
std::string shownDigits(const ChapterDigitPicker& picker) {
  std::string out;
  for (int i = 0; i < picker.digitCount(); ++i) out += static_cast<char>('0' + picker.digit(i));
  return out;
}
}  // namespace

TEST(ChapterDigitPicker, StartsOnGivenChapterWithLeadingZeros) {
  const ChapterDigitPicker psalms(150, 23);
  EXPECT_EQ(psalms.digitCount(), 3);
  EXPECT_EQ(shownDigits(psalms), "023");
  EXPECT_EQ(psalms.chapter(), 23);
  EXPECT_EQ(psalms.focusedDigit(), 0);
  EXPECT_EQ(psalms.state(0), DigitState::Focused);
  EXPECT_EQ(psalms.state(1), DigitState::Pending);
  EXPECT_EQ(psalms.outcome(), Outcome::Editing);
}

TEST(ChapterDigitPicker, ConfirmLocksDigitsLeftToRightThenOpensChapter) {
  ChapterDigitPicker psalms(150, 23);
  psalms.confirm();
  EXPECT_EQ(psalms.focusedDigit(), 1);
  EXPECT_EQ(psalms.state(0), DigitState::Confirmed);
  EXPECT_EQ(psalms.state(1), DigitState::Focused);
  psalms.confirm();
  EXPECT_EQ(psalms.outcome(), Outcome::Editing);
  psalms.confirm();
  EXPECT_EQ(psalms.outcome(), Outcome::OpenChapter);
  EXPECT_EQ(psalms.chapter(), 23);
}

TEST(ChapterDigitPicker, BackStepsToPreviousDigitAndExitsFromFirst) {
  ChapterDigitPicker psalms(150, 23);
  psalms.confirm();
  psalms.confirm();
  psalms.back();
  EXPECT_EQ(psalms.focusedDigit(), 1);
  EXPECT_EQ(psalms.outcome(), Outcome::Editing);
  psalms.back();
  EXPECT_EQ(psalms.focusedDigit(), 0);
  EXPECT_EQ(psalms.outcome(), Outcome::Editing);
  psalms.back();
  EXPECT_EQ(psalms.outcome(), Outcome::ExitToBookSelector);
}

TEST(ChapterDigitPicker, OneDigitBookOpensOnFirstConfirm) {
  ChapterDigitPicker ruth(4, 1);
  EXPECT_EQ(ruth.digitCount(), 1);
  ruth.confirm();
  EXPECT_EQ(ruth.outcome(), Outcome::OpenChapter);
  EXPECT_EQ(ruth.chapter(), 1);
}

TEST(ChapterDigitPicker, UpAndDownWrapWithinTheDigitsRange) {
  ChapterDigitPicker psalms(150, 23);
  psalms.up();
  EXPECT_EQ(shownDigits(psalms), "123");
  psalms.up();
  EXPECT_EQ(shownDigits(psalms), "023");
  psalms.down();
  EXPECT_EQ(shownDigits(psalms), "123");
}

TEST(ChapterDigitPicker, EarlierDigitClampsLaterDigitsToARealChapter) {
  ChapterDigitPicker psalms(150, 23);
  psalms.up();  // 1 _ _
  psalms.confirm();
  EXPECT_EQ(shownDigits(psalms), "123");
  psalms.up();
  psalms.up();
  psalms.up();
  EXPECT_EQ(shownDigits(psalms), "150");  // 153 would not exist
}

TEST(ChapterDigitPicker, ShownNumberNeverExceedsChapterCount) {
  ChapterDigitPicker psalms(150, 99);
  psalms.up();
  EXPECT_EQ(shownDigits(psalms), "150");
  EXPECT_EQ(psalms.chapter(), 150);
  psalms.confirm();
  psalms.up();  // second digit can only be 0..5 under a leading 1
  EXPECT_EQ(shownDigits(psalms), "100");
}

TEST(ChapterDigitPicker, ChapterZeroCannotBeSet) {
  ChapterDigitPicker psalms(150, 1);
  psalms.confirm();
  psalms.confirm();
  EXPECT_EQ(shownDigits(psalms), "001");
  psalms.down();
  EXPECT_EQ(shownDigits(psalms), "009");
  psalms.up();
  EXPECT_EQ(shownDigits(psalms), "001");
}

TEST(ChapterDigitPicker, SingleDigitBooksUseOneToCount) {
  ChapterDigitPicker nine(9, 9);
  nine.up();
  EXPECT_EQ(nine.chapter(), 1);
  nine.down();
  EXPECT_EQ(nine.chapter(), 9);

  ChapterDigitPicker two(2, 1);
  two.down();
  EXPECT_EQ(two.chapter(), 2);

  ChapterDigitPicker one(1, 1);
  one.up();
  one.down();
  EXPECT_EQ(one.chapter(), 1);
}

TEST(ChapterDigitPicker, TwentyOneChapterBookLimitsSecondDigitUnderTwo) {
  ChapterDigitPicker john(21, 1);
  EXPECT_EQ(shownDigits(john), "01");
  john.down();  // first digit range is 0..2
  EXPECT_EQ(shownDigits(john), "21");
  john.confirm();
  john.up();
  EXPECT_EQ(shownDigits(john), "20");
  john.up();
  EXPECT_EQ(shownDigits(john), "21");
}

TEST(ChapterDigitPicker, FiftyChapterBookClampsSecondDigitUnderFive) {
  ChapterDigitPicker genesis(50, 49);
  genesis.up();
  EXPECT_EQ(shownDigits(genesis), "50");
  genesis.up();
  EXPECT_EQ(shownDigits(genesis), "01");  // 00 is not a chapter
}

TEST(ChapterDigitPicker, StartOutsideBookStartsOnValidChapter) {
  EXPECT_EQ(ChapterDigitPicker(21, 0).chapter(), 1);
  EXPECT_EQ(ChapterDigitPicker(21, 40).chapter(), 21);
}

// ---- Bible Index build ----

#include <algorithm>
#include <map>
#include <string>
#include <vector>

#include "BibleCatalog.h"
#include "BibleIndex.h"

namespace {

// Same layout as the real NWT EPUB: biblebooknav.xhtml links each Bible Book to
// biblechapternavN.xhtml (or straight to the chapter for one-chapter books), and
// each chapter page links to <id>.xhtml, <id>-split2.xhtml, ...
class FakeBible final : public bible::BibleSource {
 public:
  std::vector<std::string> spine;
  std::map<std::string, std::string> items;

  int spineCount() const override { return static_cast<int>(spine.size()); }
  bool spineHref(const int index, std::string& href) const override {
    if (index < 0 || index >= spineCount()) return false;
    href = spine[index];
    return true;
  }
  bool readItem(const std::string& href, Print& out) const override {
    const auto it = items.find(href);
    if (it == items.end()) return false;
    const auto* bytes = reinterpret_cast<const uint8_t*>(it->second.data());
    for (size_t pos = 0; pos < it->second.size(); pos += 100) {
      const size_t len = std::min<size_t>(100, it->second.size() - pos);
      if (out.write(bytes + pos, len) != len) return false;
    }
    return true;
  }

  int spineIndexOf(const std::string& file) const {
    const auto it = std::find(spine.begin(), spine.end(), "OEBPS/" + file);
    return it == spine.end() ? -1 : static_cast<int>(it - spine.begin());
  }
};

std::string chapterFile(const int book, const int chapter) {
  const std::string id = std::to_string(1001061105 + book);
  return chapter == 1 ? id + ".xhtml" : id + "-split" + std::to_string(chapter) + ".xhtml";
}

std::string navFile(const int book) { return "biblechapternav" + std::to_string(book + 1) + ".xhtml"; }

std::string page(const std::string& body) {
  return "<?xml version=\"1.0\" encoding=\"utf-8\" ?>\n"
         "<html xmlns=\"http://www.w3.org/1999/xhtml\"><head><title>Nav</title>"
         "<link rel=\"stylesheet\" href=\"css/epubs.css\" type=\"text/css\" /></head><body>" +
         body + "</body></html>";
}

std::string chapterNavPage(const int book, const int chapters) {
  std::string body =
      "<h2><a href=\"biblebooknav.xhtml\">" + std::string(bible::bookInfo(book).name) + "</a></h2><table><tr>";
  for (int c = 1; c <= chapters; ++c) {
    body += "<td> <a href=\"" + chapterFile(book, c) + "\">" + std::to_string(c) + "</a></td>";
  }
  return page(body + "</tr></table>");
}

FakeBible makeFakeBible() {
  FakeBible bible;
  bible.spine = {"OEBPS/cover.xhtml", "OEBPS/toc.xhtml", "OEBPS/biblebooknav.xhtml", "OEBPS/1001061100.xhtml"};
  std::string bookNav = "<table><tr><td colspan=\"5\"><strong>Hebrew Scriptures</strong></td></tr><tr>";
  for (int b = 0; b < bible::BOOK_COUNT; ++b) {
    const int chapters = bible::bookInfo(b).chapterCount;
    bible.spine.push_back("OEBPS/" + std::to_string(1001061300 + b) + ".xhtml");  // book outline
    if (chapters > 1) {
      bible.spine.push_back("OEBPS/" + navFile(b));
      bible.items["OEBPS/" + navFile(b)] = chapterNavPage(b, chapters);
    }
    for (int c = 1; c <= chapters; ++c) bible.spine.push_back("OEBPS/" + chapterFile(b, c));
    const std::string target = chapters > 1 ? navFile(b) : chapterFile(b, 1);
    bookNav += "<td> <a href=\"" + target + "\">" + bible::bookInfo(b).abbreviation + "</a></td>";
  }
  bible.items["OEBPS/biblebooknav.xhtml"] = page(bookNav + "</tr></table>");
  bible.spine.push_back("OEBPS/1001061105-extracted.xhtml");  // footnotes sit after Revelation
  return bible;
}

int bookNumber(const char* abbreviation) {
  for (int b = 0; b < bible::BOOK_COUNT; ++b) {
    if (std::string(bible::bookInfo(b).abbreviation) == abbreviation) return b;
  }
  return -1;
}

}  // namespace

TEST(BibleIndexBuild, MapsEveryChapterOfAMultiChapterBook) {
  const FakeBible source = makeFakeBible();
  const auto index = bible::buildBibleIndex(source);
  ASSERT_NE(index, nullptr);
  const int john = bookNumber("Joh");
  EXPECT_EQ(index->spineIndex(john, 1), source.spineIndexOf("1001061147.xhtml"));
  EXPECT_EQ(index->spineIndex(john, 2), source.spineIndexOf("1001061147-split2.xhtml"));
  EXPECT_EQ(index->spineIndex(john, 21), source.spineIndexOf("1001061147-split21.xhtml"));
  EXPECT_EQ(index->spineIndex(0, 1), source.spineIndexOf("1001061105.xhtml"));
  EXPECT_EQ(index->spineIndex(bookNumber("Re"), 22), source.spineIndexOf("1001061170-split22.xhtml"));
}

TEST(BibleIndexBuild, OneChapterBookLinksStraightToItsChapter) {
  const FakeBible source = makeFakeBible();
  const auto index = bible::buildBibleIndex(source);
  ASSERT_NE(index, nullptr);
  EXPECT_EQ(index->spineIndex(bookNumber("Ob"), 1), source.spineIndexOf("1001061135.xhtml"));
  EXPECT_EQ(index->spineIndex(bookNumber("Jude"), 1), source.spineIndexOf("1001061169.xhtml"));
}

TEST(BibleIndexBuild, FailsWhenAChapterNavPageIsMissing) {
  FakeBible source = makeFakeBible();
  source.items.erase("OEBPS/biblechapternav19.xhtml");
  EXPECT_EQ(bible::buildBibleIndex(source), nullptr);
}

TEST(BibleIndexBuild, FailsWhenTheBookNavPageIsMissing) {
  FakeBible source = makeFakeBible();
  source.spine.erase(source.spine.begin() + 2);
  EXPECT_EQ(bible::buildBibleIndex(source), nullptr);
}

TEST(BibleIndexBuild, FailsOnMalformedMarkup) {
  FakeBible source = makeFakeBible();
  std::string& psalms = source.items["OEBPS/biblechapternav19.xhtml"];
  psalms.erase(psalms.find("</table>"));
  EXPECT_EQ(bible::buildBibleIndex(source), nullptr);
}

TEST(BibleIndexBuild, FailsWhenChapterCountDiffersFromCatalog) {
  FakeBible source = makeFakeBible();
  source.items["OEBPS/biblechapternav43.xhtml"] = chapterNavPage(bookNumber("Joh"), 20);
  EXPECT_EQ(bible::buildBibleIndex(source), nullptr);
}

TEST(BibleIndexBuild, FailsWhenAChapterIsNotInTheSpine) {
  FakeBible source = makeFakeBible();
  source.spine.erase(source.spine.begin() + source.spineIndexOf("1001061147-split5.xhtml"));
  EXPECT_EQ(bible::buildBibleIndex(source), nullptr);
}

TEST(BibleIndexBuild, FailsWhenBookNavHasTooFewBooks) {
  FakeBible source = makeFakeBible();
  std::string& books = source.items["OEBPS/biblebooknav.xhtml"];
  const size_t revelation = books.rfind("<td>");
  books.erase(revelation, books.find("</td>", revelation) + 5 - revelation);
  EXPECT_EQ(bible::buildBibleIndex(source), nullptr);
}

// ---- Current-book lookup ----

namespace {
struct Located {
  int book;
  int chapter;
};

Located locate(const FakeBible& source, const bible::BibleIndex& index, const std::string& file) {
  const auto place = index.locate(source.spineIndexOf(file));
  return {place.book, place.chapter};
}
}  // namespace

TEST(BibleIndexLookup, FirstAndMiddleChaptersMapToTheirBookAndChapter) {
  const FakeBible source = makeFakeBible();
  const auto index = bible::buildBibleIndex(source);
  ASSERT_NE(index, nullptr);
  const Located john1 = locate(source, *index, "1001061147.xhtml");
  EXPECT_EQ(john1.book, bookNumber("Joh"));
  EXPECT_EQ(john1.chapter, 1);
  const Located psalm23 = locate(source, *index, "1001061123-split23.xhtml");
  EXPECT_EQ(psalm23.book, bookNumber("Ps"));
  EXPECT_EQ(psalm23.chapter, 23);
}

TEST(BibleIndexLookup, PageBetweenBooksBelongsToThePreviousBook) {
  const FakeBible source = makeFakeBible();
  const auto index = bible::buildBibleIndex(source);
  ASSERT_NE(index, nullptr);
  // Exodus' outline and chapter nav page come after Genesis 50.
  const Located outline = locate(source, *index, "1001061301.xhtml");
  EXPECT_EQ(outline.book, 0);
  EXPECT_EQ(outline.chapter, 0);
  const Located nav = locate(source, *index, "biblechapternav2.xhtml");
  EXPECT_EQ(nav.book, 0);
  EXPECT_EQ(nav.chapter, 0);
}

TEST(BibleIndexLookup, IntroBeforeGenesisMapsToGenesis) {
  const FakeBible source = makeFakeBible();
  const auto index = bible::buildBibleIndex(source);
  ASSERT_NE(index, nullptr);
  EXPECT_EQ(index->locate(0).book, 0);
  EXPECT_EQ(index->locate(0).chapter, 0);
  EXPECT_EQ(locate(source, *index, "1001061100.xhtml").book, 0);
}

TEST(BibleIndexLookup, LastSpineItemsMapToRevelation) {
  const FakeBible source = makeFakeBible();
  const auto index = bible::buildBibleIndex(source);
  ASSERT_NE(index, nullptr);
  const Located last = locate(source, *index, "1001061170-split22.xhtml");
  EXPECT_EQ(last.book, bookNumber("Re"));
  EXPECT_EQ(last.chapter, 22);
  const auto footnotes = index->locate(source.spineCount() - 1);
  EXPECT_EQ(footnotes.book, bookNumber("Re"));
  EXPECT_EQ(footnotes.chapter, 0);
}

// ---- Bible Index storage ----

#include <filesystem>
#include <fstream>

#include "BibleIndexFile.h"

namespace {
std::string tempIndexPath(const char* name) {
  return (std::filesystem::temp_directory_path() / (std::string("bible_test_") + name + ".bin")).string();
}

void patchByte(const std::string& path, const std::streamoff offset, const char value) {
  std::fstream file(path, std::ios::in | std::ios::out | std::ios::binary);
  file.seekp(offset);
  file.put(value);
}

constexpr uint32_t SOURCE_SIZE = 15652378;
}  // namespace

TEST(BibleIndexFile, SaveThenLoadGivesTheSameIndex) {
  const FakeBible source = makeFakeBible();
  const auto built = bible::buildBibleIndex(source);
  ASSERT_NE(built, nullptr);
  const std::string path = tempIndexPath("roundtrip");
  ASSERT_TRUE(bible::saveBibleIndex(path, *built, SOURCE_SIZE));
  const auto loaded = bible::loadBibleIndex(path, SOURCE_SIZE);
  ASSERT_NE(loaded, nullptr);
  for (int slot = 0; slot < bible::CHAPTER_COUNT; ++slot) {
    ASSERT_EQ(loaded->spineAtSlot(slot), built->spineAtSlot(slot)) << "slot " << slot;
  }
  std::filesystem::remove(path);
}

TEST(BibleIndexFile, RejectsAnotherCacheVersion) {
  const auto built = bible::buildBibleIndex(makeFakeBible());
  ASSERT_NE(built, nullptr);
  const std::string path = tempIndexPath("version");
  ASSERT_TRUE(bible::saveBibleIndex(path, *built, SOURCE_SIZE));
  patchByte(path, 0, static_cast<char>(bible::BIBLE_INDEX_VERSION + 1));
  EXPECT_EQ(bible::loadBibleIndex(path, SOURCE_SIZE), nullptr);
  std::filesystem::remove(path);
}

TEST(BibleIndexFile, RejectsAnIndexBuiltFromAnotherFile) {
  const auto built = bible::buildBibleIndex(makeFakeBible());
  ASSERT_NE(built, nullptr);
  const std::string path = tempIndexPath("source");
  ASSERT_TRUE(bible::saveBibleIndex(path, *built, SOURCE_SIZE));
  EXPECT_EQ(bible::loadBibleIndex(path, SOURCE_SIZE + 1), nullptr);
  std::filesystem::remove(path);
}

TEST(BibleIndexFile, RejectsTruncatedOrMissingFile) {
  const auto built = bible::buildBibleIndex(makeFakeBible());
  ASSERT_NE(built, nullptr);
  const std::string path = tempIndexPath("truncated");
  ASSERT_TRUE(bible::saveBibleIndex(path, *built, SOURCE_SIZE));
  std::filesystem::resize_file(path, std::filesystem::file_size(path) - 2);
  EXPECT_EQ(bible::loadBibleIndex(path, SOURCE_SIZE), nullptr);
  std::filesystem::remove(path);
  EXPECT_EQ(bible::loadBibleIndex(path, SOURCE_SIZE), nullptr);
}
