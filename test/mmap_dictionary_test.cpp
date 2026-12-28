// 校验 MmapDictionary 与 MbDictionaryTable 的语义一致性（1000 组前缀）。
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "common.h"
#include "mmap_dictionary.h"

int main()
{
    const char *mbEnv = std::getenv("FREEWB_TEST_MB");
    const char *fwiEnv = std::getenv("FREEWB_TEST_FWI");
    const std::string mbPath = mbEnv ? mbEnv : "data/mb/default/wbzx.mb";
    const std::string fwiPath = fwiEnv ? fwiEnv : "build-linux/wbzx.fwi";

    freewb::MbDictionaryTable legacy;
    if (!legacy.loadFromFile(mbPath))
    {
        std::cerr << "failed to load " << mbPath << "\n";
        return 1;
    }
    freewb::MmapDictionary mmapDict;
    if (!mmapDict.load(fwiPath))
    {
        std::cerr << "failed to load " << fwiPath << "\n";
        return 1;
    }
    if (legacy.records().size() != mmapDict.recordCount())
    {
        std::cerr << "record count mismatch\n";
        return 1;
    }

    const auto &records = legacy.records();
    std::mt19937 rng(20261010);
    std::vector<std::string> prefixes;
    prefixes.reserve(1000);
    for (int i = 0; i < 1000; ++i)
    {
        const auto &rec = records[rng() % records.size()];
        const std::size_t len = 1 + (rng() % rec.first.size());
        prefixes.push_back(rec.first.substr(0, len));
    }
    // 覆盖空前缀以外的最短/最长边界
    prefixes.push_back("a");
    prefixes.push_back("z");
    prefixes.push_back("zzzzzzzz");

    for (const auto &prefix : prefixes)
    {
        freewb::CandidatePayload expected;
        legacy.appendCandidatesForPrefix(prefix, expected);
        std::vector<std::string_view> texts, codes;
        mmapDict.appendCandidatesForPrefixView(prefix, texts, codes);
        if (expected.texts.size() != texts.size() || expected.fullCodes.size() != codes.size())
        {
            std::cerr << "size mismatch for prefix=" << prefix << " legacy=" << expected.texts.size()
                      << " mmap=" << texts.size() << "\n";
            return 1;
        }
        for (std::size_t i = 0; i < texts.size(); ++i)
        {
            if (expected.texts[i] != texts[i] || expected.fullCodes[i] != codes[i])
            {
                std::cerr << "content mismatch for prefix=" << prefix << " at " << i << "\n";
                return 1;
            }
        }
    }

    // 抽检 bitset 与精确查询
    for (std::size_t i = 0; i < records.size(); i += 997)
    {
        auto rec = mmapDict.recordAt(static_cast<uint32_t>(i));
        if (rec.code != records[i].first || rec.hz != records[i].second)
        {
            std::cerr << "recordAt mismatch at " << i << "\n";
            return 1;
        }
        if (!mmapDict.hasEntry(rec.code, rec.hz) || !mmapDict.hasExactCode(rec.code))
        {
            std::cerr << "hasEntry/hasExactCode mismatch at " << i << "\n";
            return 1;
        }
    }

    std::cout << "mmap_dictionary_test OK: " << prefixes.size() << " prefixes, " << mmapDict.recordCount()
              << " records, table=" << mmapDict.tableName() << "\n";
    return 0;
}
