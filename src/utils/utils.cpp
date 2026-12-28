#include "utils.h"

#include <vector>

namespace freewb
{
const std::string userFreewbPath()
{
    const char *home = std::getenv("HOME");
    if (!home || !*home)
    {
        return {};
    }
#ifdef __APPLE__
    return std::string(home) + "/Library/Application Support/FreeWB";
#else
    return std::string(home) + "/.local/freewb";
#endif
}
} // namespace freewb