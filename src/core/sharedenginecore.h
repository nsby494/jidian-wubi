#ifndef FREEWB_SHARED_ENGINE_CORE_H
#define FREEWB_SHARED_ENGINE_CORE_H

#include <string>

#include "mmap_dictionary.h"

namespace freewb
{

/** 进程级只读字典核心。
 * 所有 IMK 会话共享同一组 mmap 映射，避免每个会话重复加载 44.3 万条记录。
 * 会话级可变状态（用户词库、调频、预编辑、候选）仍由各自的 WbzxEngine/PyEngine 持有。 */
class SharedEngineCore
{
public:
    static SharedEngineCore &instance();

    /** 从 dataDir 加载 wbzx.fwi / pinyin.fwi（幂等）。
     * @return 两份字典均加载成功返回 true；否则保持未加载状态并返回 false。 */
    bool configure(const std::string &dataDir);

    bool isLoaded() const { return wbzx_.isLoaded() && py_.isLoaded(); }
    const MmapDictionary *wbzxDictionary() const { return wbzx_.isLoaded() ? &wbzx_ : nullptr; }
    const MmapDictionary *pyDictionary() const { return py_.isLoaded() ? &py_ : nullptr; }

private:
    SharedEngineCore() = default;
    MmapDictionary wbzx_;
    MmapDictionary py_;
};

} // namespace freewb

#endif
