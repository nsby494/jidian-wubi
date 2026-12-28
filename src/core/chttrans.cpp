#include "chttrans.h"

#include "config.h"
#include "freewb.h"
#include "idbus.h"
#include "log.h"
#include "settings.h"

namespace freewb
{

void Chttrans::loadPair(const std::string &s2tProfile, const std::string &t2sProfile) const
{
    const std::string s2tPath = s2tProfile.empty() ? std::string(FREEWB_INSTALL_PKGDATADIR "/s2t/s2t.json") : s2tProfile;
    try
    {
        s2t_ = std::make_unique<opencc::SimpleConverter>(s2tPath);
    }
    catch (const std::exception &)
    {
        FREEWB_ERROR("Failed to load s2t converter: {}", s2tPath);
        s2t_.reset();
    }
}

Chttrans::Chttrans(Freewb *freewb) : freewb_(freewb)
{
    // 懒加载 OpenCC 数据：仅在真正启用简繁转换时才分配 .ocd2 词库。
    available_ = settings::instance().get_simpTradFlg();
    notifyToolbarProperty();
}

void Chttrans::notifyToolbarProperty() const
{
    if (freewb_ == nullptr || freewb_->dbusProxy() == nullptr)
    {
        return;
    }
    freewb_->dbusProxy()->callPanelUpdateProperties({available_ ? "chttrans:active" : "chttrans:inactive"});
}

const char *Chttrans::name() const
{
    return "core:chttrans";
}

bool Chttrans::available() const
{
    return available_;
}

void Chttrans::changeAvailable()
{
    available_ = !available_;
}

void Chttrans::simpToTrad(std::string &text) const
{
    if (!available_)
    {
        return;
    }
    if (!loadAttempted_)
    {
        loadAttempted_ = true;
        loadPair(std::string(), std::string());
    }
    if (!s2t_)
    {
        return;
    }

    try
    {
        text = s2t_->Convert(text);
    }
    catch (const std::exception &)
    {
        FREEWB_ERROR("Failed to convert text to trad: {}", text);
    }
}

} // namespace freewb
