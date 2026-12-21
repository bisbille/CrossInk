#include "BookPageTable.h"

#include <Logging.h>

#include <algorithm>
#include <array>

#include "Epub.h"
#include "PreparedEpubLayout.h"
#include "Section.h"

namespace book_page_table {
namespace {

constexpr uint32_t Magic = 0x50545843;  // "CXTP"
constexpr uint32_t Version = 2;

struct Header {
  uint32_t magic;
  uint32_t version;
  std::array<uint32_t, 3> layout;
  uint32_t spineCount;
};

}  // namespace

bool load(const Epub& epub, const ReaderRenderSpec& spec, int spineCount, std::vector<uint16_t>& pageCounts,
          std::vector<uint32_t>& wordCounts) {
  pageCounts.clear();
  wordCounts.clear();
  if (spineCount <= 0) return false;
  // Chapter republishing removes the prepared-layout receipt without touching this file, so
  // the receipt's absence is a cheap, reliable sign this table may be stale.
  if (!Storage.exists(prepared_epub_layout::path(epub.getCachePath()).c_str())) return false;

  auto file = Storage.open(path(epub.getCachePath()).c_str());
  if (!file) return false;
  const uint64_t expectedSize = sizeof(Header) + static_cast<uint64_t>(spineCount) * (sizeof(uint16_t) + sizeof(uint32_t));
  Header header{};
  const bool readHeader =
      file.fileSize64() == expectedSize && file.read(reinterpret_cast<uint8_t*>(&header), sizeof(header)) == sizeof(header);
  if (!readHeader || header.magic != Magic || header.version != Version ||
      header.spineCount != static_cast<uint32_t>(spineCount) || header.layout != Section::completedLayoutIdentity(epub, spec)) {
    file.close();
    return false;
  }
  pageCounts.resize(static_cast<size_t>(spineCount));
  wordCounts.resize(static_cast<size_t>(spineCount));
  const size_t pageBytes = static_cast<size_t>(spineCount) * sizeof(uint16_t);
  const size_t wordBytes = static_cast<size_t>(spineCount) * sizeof(uint32_t);
  const bool readPages = file.read(reinterpret_cast<uint8_t*>(pageCounts.data()), pageBytes) == pageBytes;
  const bool readWords = readPages && file.read(reinterpret_cast<uint8_t*>(wordCounts.data()), wordBytes) == wordBytes;
  const bool closed = file.close();
  if (!readWords || !closed) {
    pageCounts.clear();
    wordCounts.clear();
    return false;
  }
  return true;
}

void save(const Epub& epub, const ReaderRenderSpec& spec, const std::vector<uint16_t>& pageCounts,
          const std::vector<uint32_t>& wordCounts) {
  if (pageCounts.size() != wordCounts.size()) {
    LOG_ERR("CHG", "Page table counts mismatch: %zu pages vs %zu words", pageCounts.size(), wordCounts.size());
    return;
  }
  Header header{};
  header.magic = Magic;
  header.version = Version;
  header.layout = Section::completedLayoutIdentity(epub, spec);
  header.spineCount = static_cast<uint32_t>(pageCounts.size());

  const auto destination = path(epub.getCachePath());
  HalFile file;
  if (!Storage.openFileForWrite("CHG", destination.c_str(), file)) return;
  const size_t pageBytes = pageCounts.size() * sizeof(uint16_t);
  const size_t wordBytes = wordCounts.size() * sizeof(uint32_t);
  bool written = file.write(reinterpret_cast<const uint8_t*>(&header), sizeof(header)) == sizeof(header);
  written = written && file.write(reinterpret_cast<const uint8_t*>(pageCounts.data()), pageBytes) == pageBytes;
  written = written && file.write(reinterpret_cast<const uint8_t*>(wordCounts.data()), wordBytes) == wordBytes;
  const bool closed = file.close();
  if (!written || !closed) {
    LOG_ERR("CHG", "Could not save page table: %s", destination.c_str());
    Storage.remove(destination.c_str());
  }
}

bool resolveStablePage(const std::vector<uint32_t>& wordCounts, int currentSpineIndex, float spineProgress,
                       uint32_t& currentPage, uint32_t& pageCount) {
  currentPage = 0;
  pageCount = 0;
  if (currentSpineIndex < 0 || static_cast<size_t>(currentSpineIndex) >= wordCounts.size()) return false;

  uint64_t totalWords = 0;
  uint64_t wordsBeforeCurrentSpine = 0;
  for (size_t i = 0; i < wordCounts.size(); ++i) {
    totalWords += wordCounts[i];
    if (i < static_cast<size_t>(currentSpineIndex)) wordsBeforeCurrentSpine += wordCounts[i];
  }
  if (totalWords == 0) return false;

  const uint32_t totalPages = static_cast<uint32_t>((totalWords + kWordsPerStablePage - 1) / kWordsPerStablePage);
  if (totalPages == 0) return false;

  const float clampedProgress = std::clamp(spineProgress, 0.0f, 1.0f);
  const uint64_t completedWords =
      wordsBeforeCurrentSpine +
      static_cast<uint64_t>(clampedProgress * static_cast<float>(wordCounts[static_cast<size_t>(currentSpineIndex)]));
  currentPage = std::min<uint32_t>(static_cast<uint32_t>(completedWords / kWordsPerStablePage) + 1, totalPages);
  pageCount = totalPages;
  return true;
}

}  // namespace book_page_table
