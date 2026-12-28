// 验证共享 mmap 字典模式下 WbzxEngine / PyEngine 结果与 .mb 传统路径一致。
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>

#include "mmap_dictionary.h"
#include "py.h"
#include "wbzx.h"

using freewb::CandidatePayload;

static bool samePayload(const CandidatePayload &a, const CandidatePayload &b)
{
    if (a.texts != b.texts || a.fullCodes != b.fullCodes) return false;
    const std::size_t n = std::min(a.texts.size(), a.prompts.size());
    const std::size_t m = std::min(b.texts.size(), b.prompts.size());
    if (n != m) return false;
    for (std::size_t i = 0; i < n; ++i)
        if (a.prompts[i] != b.prompts[i]) return false;
    return true;
}

int main()
{
    const char *wbzxFwi = std::getenv("FREEWB_TEST_WBZX_FWI");
    const char *pyFwi = std::getenv("FREEWB_TEST_PY_FWI");
    const std::string wbzxPath = wbzxFwi ? wbzxFwi : "build-linux/wbzx.fwi";
    const std::string pyPath = pyFwi ? pyFwi : "build-linux/pinyin.fwi";

    freewb::MmapDictionary wbzxDict;
    freewb::MmapDictionary pyDict;
    if (!wbzxDict.load(wbzxPath) || !pyDict.load(pyPath))
    {
        std::cerr << "failed to load fwi: " << wbzxPath << " / " << pyPath << "\n";
        return 1;
    }

    {
        freewb::WbzxEngine legacy;
        freewb::WbzxEngine shared(&wbzxDict);
        for (const char *code : {"g", "e", "x", "gg", "kkkk", "zz"})
        {
            legacy.putKey(code);
            shared.putKey(code);
            if (!samePayload(legacy.getResult(), shared.getResult()))
            {
                std::cerr << "wbzx mismatch for code=" << code << " legacy=" << legacy.getResult().texts.size()
                          << " shared=" << shared.getResult().texts.size() << "\n";
                return 1;
            }
        }
    }

    {
        freewb::PyEngine legacy;
        freewb::PyEngine shared(&pyDict);
        for (const char *code : {"n", "ni", "nihao", "zhong", "zhongguo"})
        {
            legacy.putKey(code);
            shared.putKey(code);
            if (!samePayload(legacy.getResult(), shared.getResult()))
            {
                std::cerr << "py mismatch for code=" << code << " legacy=" << legacy.getResult().texts.size()
                          << " shared=" << shared.getResult().texts.size() << "\n";
                return 1;
            }
        }
    }

    std::cout << "shared_dictionary_engine_test OK\n";
    return 0;
}
