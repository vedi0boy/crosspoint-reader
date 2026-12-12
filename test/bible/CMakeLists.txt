find_package(EXPAT REQUIRED)

add_executable(BibleTest
  BibleTest.cpp
  ${REPO_ROOT}/lib/Bible/BibleBackRoute.cpp
  ${REPO_ROOT}/lib/Bible/BibleCatalog.cpp
  ${REPO_ROOT}/lib/Bible/BibleIndex.cpp
  ${REPO_ROOT}/lib/Bible/BibleIndexFile.cpp
  ${REPO_ROOT}/lib/Bible/ChapterDigitPicker.cpp
)

target_include_directories(BibleTest PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/stubs
  ${REPO_ROOT}/lib/Bible
  ${REPO_ROOT}/lib/Memory
  ${REPO_ROOT}/lib/Serialization
  ${REPO_ROOT}/lib/XmlParserUtils
  ${REPO_ROOT}/test/chapter_html_slim_parser/stubs
)

target_link_libraries(BibleTest PRIVATE
  crosspoint_test_common
  EXPAT::EXPAT
  GTest::gtest_main
)

gtest_discover_tests(BibleTest)
