#pragma once

#include <HalStorage.h>

#include <cstdint>
#include <string>
#include <vector>

class Epub;
struct ReaderRenderSpec;

// Per-chapter real page counts and word counts, written once prepareBookWhileCharging finishes
// a full pass over every chapter of a book.
namespace book_page_table {

inline std::string path(const std::string& cachePath) { return cachePath + "/layout/page-table.bin"; }

// Cheap read for display purposes: a small fixed header, not prepared_epub_layout::matches()'s
// full per-chapter directory walk.
bool load(const Epub& epub, const ReaderRenderSpec& spec, int spineCount, std::vector<uint16_t>& pageCounts,
          std::vector<uint32_t>& wordCounts);

void save(const Epub& epub, const ReaderRenderSpec& spec, const std::vector<uint16_t>& pageCounts,
          const std::vector<uint32_t>& wordCounts);

// Commonly cited words-per-printed-page estimate for trade fiction; never to change once shipped.
constexpr uint32_t kWordsPerStablePage = 250;

// Mirrors Epub::resolveReferencePage()'s interpolation, against locally computed word counts
// instead of a publisher-supplied x-locations.json.
bool resolveStablePage(const std::vector<uint32_t>& wordCounts, int currentSpineIndex, float spineProgress,
                       uint32_t& currentPage, uint32_t& pageCount);

}  // namespace book_page_table
