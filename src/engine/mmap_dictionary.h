#ifndef FREEWB_MMAP_DICTIONARY_H
#define FREEWB_MMAP_DICTIONARY_H

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace freewb
{

/** 只读 mmap 字典视图（.fwi v1）。
 * 字符串以 string_view 形式借用映射内存，查询路径零堆分配；
 * 内核页缓存可在多个会话/进程间共享。 */
class MmapDictionary
{
public:
    struct RecordView
    {
        std::string_view code;
        std::string_view hz;
        bool singleChar = false;
    };

    MmapDictionary() = default;
    explicit MmapDictionary(const std::string &path);
    ~MmapDictionary();

    MmapDictionary(const MmapDictionary &) = delete;
    MmapDictionary &operator=(const MmapDictionary &) = delete;
    MmapDictionary(MmapDictionary &&other) noexcept;
    MmapDictionary &operator=(MmapDictionary &&other) noexcept;

    bool load(const std::string &path);
    void unload();
    bool isLoaded() const { return mapped_ != nullptr; }
    uint32_t recordCount() const { return recordCount_; }
    std::string tableName() const;

    RecordView recordAt(uint32_t index) const;
    bool isSingleCharRecord(uint32_t index) const;

    /** 与 MbDictionaryTable::appendCandidatesForPrefix 语义一致（按编码有序、前缀连续区间）。 */
    void appendCandidatesForPrefixView(const std::string &prefix, std::vector<std::string_view> &texts,
                                       std::vector<std::string_view> &fullCodes,
                                       std::size_t maxCandidates = 1000) const;

    bool hasExactCode(std::string_view code) const;
    bool hasEntry(std::string_view code, std::string_view hz) const;
    /** 是否存在任意记录的 hz 等于 text（用于自动造词校验，仅在上屏时调用）。 */
    bool containsText(std::string_view text) const;

    /** 元数据中的 inputCode 字符串（用于兼容码表元信息查询）。 */
    std::string inputCode() const;
    std::string_view inputCodeView() const;

private:
    uint32_t lowerBoundIndex(std::string_view prefix) const;
    uint32_t offsetAt(uint32_t index) const;
    std::string_view cstrAt(uint32_t fileOffset) const;

    const uint8_t *mapped_ = nullptr;
    std::size_t mappedSize_ = 0;
    uint32_t recordCount_ = 0;
    uint32_t offsetsOffset_ = 0;
    uint32_t poolOffset_ = 0;
    uint32_t poolSize_ = 0;
    uint32_t singleBitsOffset_ = 0;
    uint32_t metaOffset_ = 0;
    uint32_t metaSize_ = 0;
};

} // namespace freewb

#endif
