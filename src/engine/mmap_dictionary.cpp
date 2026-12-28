#include "mmap_dictionary.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cstring>

namespace freewb
{
namespace
{
constexpr uint32_t kMagic = 0x31494646; // "FWI1"
constexpr uint32_t kVersion = 1;
constexpr uint32_t kHeaderSize = 40;

uint32_t readU32(const uint8_t *p)
{
    return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) | (static_cast<uint32_t>(p[3]) << 24);
}
} // namespace

MmapDictionary::MmapDictionary(const std::string &path)
{
    load(path);
}

MmapDictionary::~MmapDictionary()
{
    unload();
}

MmapDictionary::MmapDictionary(MmapDictionary &&other) noexcept
    : mapped_(other.mapped_), mappedSize_(other.mappedSize_), recordCount_(other.recordCount_),
      offsetsOffset_(other.offsetsOffset_), poolOffset_(other.poolOffset_), poolSize_(other.poolSize_),
      singleBitsOffset_(other.singleBitsOffset_), metaOffset_(other.metaOffset_), metaSize_(other.metaSize_)
{
    other.mapped_ = nullptr;
    other.mappedSize_ = 0;
    other.recordCount_ = 0;
}

MmapDictionary &MmapDictionary::operator=(MmapDictionary &&other) noexcept
{
    if (this != &other)
    {
        unload();
        mapped_ = other.mapped_;
        mappedSize_ = other.mappedSize_;
        recordCount_ = other.recordCount_;
        offsetsOffset_ = other.offsetsOffset_;
        poolOffset_ = other.poolOffset_;
        poolSize_ = other.poolSize_;
        singleBitsOffset_ = other.singleBitsOffset_;
        metaOffset_ = other.metaOffset_;
        metaSize_ = other.metaSize_;
        other.mapped_ = nullptr;
        other.mappedSize_ = 0;
        other.recordCount_ = 0;
    }
    return *this;
}

bool MmapDictionary::load(const std::string &path)
{
    unload();
    int fd = ::open(path.c_str(), O_RDONLY);
    if (fd < 0) return false;
    struct stat st {};
    if (::fstat(fd, &st) != 0 || st.st_size < static_cast<off_t>(kHeaderSize + 4))
    {
        ::close(fd);
        return false;
    }
    void *p = ::mmap(nullptr, static_cast<size_t>(st.st_size), PROT_READ, MAP_PRIVATE, fd, 0);
    ::close(fd);
    if (p == MAP_FAILED) return false;

    const uint8_t *b = static_cast<const uint8_t *>(p);
    if (readU32(b) != kMagic || readU32(b + 4) != kVersion)
    {
        ::munmap(p, static_cast<size_t>(st.st_size));
        return false;
    }
    const uint32_t n = readU32(b + 12);
    offsetsOffset_ = readU32(b + 16);
    poolOffset_ = readU32(b + 20);
    poolSize_ = readU32(b + 24);
    singleBitsOffset_ = readU32(b + 28);
    metaOffset_ = readU32(b + 32);
    metaSize_ = readU32(b + 36);
    const size_t size = static_cast<size_t>(st.st_size);
    if (offsetsOffset_ != kHeaderSize || poolOffset_ != offsetsOffset_ + (static_cast<uint64_t>(n) + 1) * 4 ||
        metaOffset_ + metaSize_ > size || static_cast<uint64_t>(singleBitsOffset_) + (n + 7) / 8 > metaOffset_)
    {
        ::munmap(p, size);
        return false;
    }

    mapped_ = b;
    mappedSize_ = size;
    recordCount_ = n;
    return true;
}

void MmapDictionary::unload()
{
    if (mapped_ != nullptr)
    {
        ::munmap(const_cast<uint8_t *>(mapped_), mappedSize_);
        mapped_ = nullptr;
        mappedSize_ = 0;
        recordCount_ = 0;
    }
}

uint32_t MmapDictionary::offsetAt(uint32_t index) const
{
    return readU32(mapped_ + offsetsOffset_ + static_cast<size_t>(index) * 4);
}

std::string_view MmapDictionary::cstrAt(uint32_t fileOffset) const
{
    const char *s = reinterpret_cast<const char *>(mapped_ + fileOffset);
    return std::string_view(s, std::strlen(s));
}

MmapDictionary::RecordView MmapDictionary::recordAt(uint32_t index) const
{
    if (!mapped_ || index >= recordCount_) return {};
    uint32_t off = offsetAt(index);
    std::string_view code = cstrAt(off);
    std::string_view hz = cstrAt(off + static_cast<uint32_t>(code.size()) + 1);
    return {code, hz, isSingleCharRecord(index)};
}

bool MmapDictionary::isSingleCharRecord(uint32_t index) const
{
    if (!mapped_ || index >= recordCount_) return false;
    return (mapped_[singleBitsOffset_ + index / 8] & (1U << (index % 8))) != 0;
}

uint32_t MmapDictionary::lowerBoundIndex(std::string_view prefix) const
{
    uint32_t lo = 0, hi = recordCount_;
    while (lo < hi)
    {
        const uint32_t mid = lo + (hi - lo) / 2;
        if (recordAt(mid).code < prefix) lo = mid + 1;
        else hi = mid;
    }
    return lo;
}

void MmapDictionary::appendCandidatesForPrefixView(const std::string &prefix, std::vector<std::string_view> &texts,
                                                   std::vector<std::string_view> &fullCodes,
                                                   std::size_t maxCandidates) const
{
    if (!mapped_ || prefix.empty()) return;
    const uint32_t begin = lowerBoundIndex(prefix);
    for (uint32_t i = begin; i < recordCount_; ++i)
    {
        const RecordView rec = recordAt(i);
        if (rec.code.size() < prefix.size() || rec.code.compare(0, prefix.size(), prefix) != 0) break;
        if (rec.hz.empty()) continue;
        texts.push_back(rec.hz);
        fullCodes.push_back(rec.code);
        if (texts.size() >= maxCandidates) return;
    }
}

bool MmapDictionary::hasExactCode(std::string_view code) const
{
    if (!mapped_ || code.empty()) return false;
    const uint32_t idx = lowerBoundIndex(code);
    return idx < recordCount_ && recordAt(idx).code == code;
}

bool MmapDictionary::hasEntry(std::string_view code, std::string_view hz) const
{
    if (!mapped_ || code.empty() || hz.empty()) return false;
    const uint32_t idx = lowerBoundIndex(code);
    for (uint32_t i = idx; i < recordCount_; ++i)
    {
        const RecordView rec = recordAt(i);
        if (rec.code != code) break;
        if (rec.hz == hz) return true;
    }
    return false;
}

bool MmapDictionary::containsText(std::string_view text) const
{
    if (!mapped_ || text.empty()) return false;
    for (uint32_t i = 0; i < recordCount_; ++i)
        if (recordAt(i).hz == text) return true;
    return false;
}

std::string MmapDictionary::tableName() const
{
    if (!mapped_) return {};
    const uint8_t *meta = mapped_ + metaOffset_;
    uint32_t len = readU32(meta);
    std::string_view blob(reinterpret_cast<const char *>(meta + 4), len);
    auto pos = blob.find("table=");
    if (pos == std::string_view::npos) return {};
    pos += 6;
    auto end = blob.find('\n', pos);
    return std::string(blob.substr(pos, end == std::string_view::npos ? end : end - pos));
}

std::string_view MmapDictionary::inputCodeView() const
{
    if (!mapped_) return {};
    const uint8_t *meta = mapped_ + metaOffset_;
    uint32_t len = readU32(meta);
    std::string_view blob(reinterpret_cast<const char *>(meta + 4), len);
    auto pos = blob.find("inputCode=");
    if (pos == std::string_view::npos) return {};
    pos += 10;
    auto end = blob.find('\n', pos);
    return blob.substr(pos, end == std::string_view::npos ? end : end - pos);
}

std::string MmapDictionary::inputCode() const
{
    return std::string(inputCodeView());
}

} // namespace freewb
