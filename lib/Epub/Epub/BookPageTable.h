#pragma once

#include <HalStorage.h>

#include <cstdint>
#include <string>
#include <vector>

class Epub;
struct ReaderRenderSpec;

// Per-chapter real page counts and word counts, written once prepareBookWhileCharging finishes
// a full pass over every chapter of a book. Lets the reader display an exact "page N of TOTAL"
// for the whole book, and derive local stable page numbers, without re-reading every chapter's
// layout cache on each status bar render.
//
// Word counts ride along for free: the chapter HTML parser that the page-count build already
// runs counts visible word tokens for its own purposes (publisher page markers). A chapter that
// is skip-rebuilt (its cache already matched the current render spec) does not re-run that
// parser, so its word count is only ever refreshed when the chapter itself is freshly built;
// until then the previous save's value, loaded up front and carried over untouched, is reused.
namespace book_page_table {

inline std::string path(const std::string& cachePath) { return cachePath + "/layout/page-table.bin"; }

// Cheap read for display purposes: checks a small fixed header (layout identity + spine
// count) against the current render spec, without prepared_epub_layout::matches()'s full
// per-chapter directory walk. Also requires the companion prepared-layout receipt to still
// exist: chapter republishing removes that receipt but never touches this file directly, so
// its absence is a reliable signal this table may no longer cover every chapter.
bool load(const Epub& epub, const ReaderRenderSpec& spec, int spineCount, std::vector<uint16_t>& pageCounts,
          std::vector<uint32_t>& wordCounts);

void save(const Epub& epub, const ReaderRenderSpec& spec, const std::vector<uint16_t>& pageCounts,
          const std::vector<uint32_t>& wordCounts);

// A fixed, content-based reference unit, deliberately independent of any device's own page
// layout: changing font size, margins or orientation never moves this number, the same way
// Kindle's own stable "locations" do not. 250 is a commonly cited words-per-printed-page
// estimate for trade fiction. Picked once and never to change: altering it would shift every
// stable page number a reader has already seen.
constexpr uint32_t kWordsPerStablePage = 250;

// Mirrors Epub::resolveReferencePage()'s interpolation, but against this book's own locally
// computed word counts instead of a publisher-supplied x-locations.json. spineProgress is the
// fraction (0 to 1) of pages already read within the current chapter.
bool resolveStablePage(const std::vector<uint32_t>& wordCounts, int currentSpineIndex, float spineProgress,
                       uint32_t& currentPage, uint32_t& pageCount);

}  // namespace book_page_table
