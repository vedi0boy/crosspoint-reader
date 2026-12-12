# Bible Mode is decided by file path, and the Bible Index lives in the Bible's book cache

The Bible is read in the ordinary EPUB reader, not a separate one, so it shares the normal book cache, progress, settings and recents. The reader is in Bible Mode whenever the open book's path is `/jw/nwt_E.epub`, however it was opened (Bible menu, Continue Reading, Recents, Browse Files). The only change in Bible Mode is that the Back press that normally goes Home goes to the Section Selector instead, and the other Back press goes Home instead of opening Browse Files. Jumping to a Chapter saves the Bible's reading position at that Chapter's start and then opens the reader normally, so the reader needs no "open at" parameter.

The Bible Index (Bible Book + Chapter → spine index) is built on the device from the EPUB's own `biblebooknav.xhtml` and `biblechapternav*.xhtml` pages the first time the Bible is browsed, and saved in the Bible's existing book cache folder. Fixed facts (66 books, abbreviations, Sections, Book Groups, chapter counts) are hard-coded.

## Considered Options

- **A flag passed on entry from the Bible menu** instead of keying on the path: rejected because the flag would have to be saved to survive "Continue Reading" after a reboot, and the Bible would then behave differently depending on how it was opened.
- **Hard-coding spine indices in firmware**: fastest, but breaks without warning if a newer NWT edition has a different spine. Building from the EPUB's nav pages copes with that.
- **A separate index file under `/jw/`**: rejected because it can go stale when the book cache is cleared or the EPUB is replaced. In the book cache, the reader's "Delete Cache" also removes the index, and it is rebuilt next time.
