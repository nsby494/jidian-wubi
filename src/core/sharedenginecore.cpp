#include "sharedenginecore.h"

#include "config.h"

namespace freewb
{

SharedEngineCore &SharedEngineCore::instance()
{
    static SharedEngineCore core;
    return core;
}

bool SharedEngineCore::configure(const std::string &dataDir)
{
    if (isLoaded()) return true;
    const std::string base = dataDir.empty() ? std::string(FREEWB_INSTALL_PKGDATADIR "/data") : dataDir;
    const std::string wbzxPath = base + "/wbzx.fwi";
    const std::string pyPath = base + "/pinyin.fwi";
    if (!wbzx_.load(wbzxPath) || !py_.load(pyPath))
    {
        wbzx_.unload();
        py_.unload();
        return false;
    }
    return true;
}

} // namespace freewb
