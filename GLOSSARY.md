# JW CrossPoint

A fork of CrossPoint Reader that adds a dedicated way to read the New World Translation Bible.

## Bible

**Bible**:
The NWT Bible EPUB the user places on the SD card at `/jw/nwt_E.epub`. It is an ordinary book that the firmware also knows how to browse by book and chapter.
_Avoid_: Bible file, NWT book

**Bible Book**:
One of the 66 canonical books (Genesis … Revelation), shown by its standard abbreviation (Ge, Ex, … Re).
_Avoid_: Book (on its own, which means any EPUB in the library)

**Section**:
One of the two groups of Bible Books: the Hebrew-Aramaic Scriptures (Genesis–Malachi) and the Christian Greek Scriptures (Matthew–Revelation).
_Avoid_: Testament, Old/New Testament, Hebrew Scriptures, Greek Scriptures

**Book Group**:
A run of Bible Books within a Section that share a tile shade (for example Law, History, Poetry, Prophets, Gospels, Acts, Letters, Revelation).
_Avoid_: Category, genre

**Chapter**:
A numbered chapter of a Bible Book. Selecting one opens the reader at its start.
_Avoid_: Section (which means something else here), spine item

**Section Selector**:
The first Bible screen, where the user picks one of the two Sections.
_Avoid_: Testament menu, Bible menu

**Book Selector**:
The screen that shows one Section's Bible Books as a grid of tiles shaded by Book Group.
_Avoid_: Bible menu, book picker

**Chapter Selector**:
The screen where the user picks one Chapter of a Bible Book by setting its number one digit at a time, and only real Chapter numbers can be set.
_Avoid_: Chapter picker, chapter menu, chapter grid

**Bible Index**:
The saved map from (Bible Book, Chapter) to a place in the Bible, built from the Bible itself the first time it is browsed.
_Avoid_: TOC, chapter table

**Bible Mode**:
The ordinary reader, opened on the Bible, with Back leading to the Section Selector instead of Home.
_Avoid_: Bible reader (which suggests a separate reader)
