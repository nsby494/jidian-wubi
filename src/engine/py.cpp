#include "py.h"

#include <fstream>
#include <vector>

#include "log.h"
#include "settings.h"
#include "utils.h"

namespace freewb
{

PyEngine::PyEngine(const MmapDictionary *sharedDictionary)
    : sharedDict_(sharedDictionary), freqOrder_("freq_order_py.txt")
{
    clearMbLoadState();
    loadDictionary();
}

PyEngine::~PyEngine() = default;

const char *PyEngine::name() const
{
    return "engine:py";
}

bool PyEngine::available() const
{
    return available_;
}

void PyEngine::changeAvailable()
{
    available_ = !available_;
}

void PyEngine::fillCandidatePayloadPrompts(const std::string &preedit, CandidatePayload &payload) const
{
    const std::size_t n = payload.texts.size();
    const std::size_t rawLen = preedit.size();
    payload.prompts.assign(n, std::string{});

    for (std::size_t i = 0; i < n; ++i)
    {
        const std::string &commitText = payload.texts[i];
        const std::string &rowCode =
            (i < payload.fullCodes.size() && !payload.fullCodes[i].empty()) ? payload.fullCodes[i] : preedit;
        std::string &out = payload.prompts[i];

        const std::size_t nch = MbDictionaryTable::utf8CharCount(commitText);
        if (nch == 1U && preedit == rowCode && wubiPrimaryCodeLookupCallback_)
        {
            const std::string w = wubiPrimaryCodeLookupCallback_(commitText);
            if (!w.empty())
            {
                out.push_back('[');
                out.append(w);
                out.push_back(']');
            }
        }

        if (rowCode.size() > rawLen)
        {
            out.append(rowCode, rawLen, std::string::npos);
        }
    }
}

void PyEngine::setWubiPrimaryCodeLookupCallback(WubiPrimaryCodeLookupCallback callback)
{
    wubiPrimaryCodeLookupCallback_ = std::move(callback);
}

void PyEngine::putKey(const char *strCode)
{
    result_.clearRows();

    if (strCode == nullptr)
    {
        return;
    }

    const std::string prefix(strCode);
    if (sharedDict_ != nullptr)
    {
        std::vector<std::string_view> texts, codes;
        sharedDict_->appendCandidatesForPrefixView(prefix, texts, codes);
        result_.texts.reserve(texts.size());
        result_.fullCodes.reserve(codes.size());
        for (std::size_t i = 0; i < texts.size(); ++i)
        {
            result_.texts.emplace_back(texts[i]);
            result_.fullCodes.emplace_back(codes[i]);
        }
    }
    else
    {
        mbTable_.appendCandidatesForPrefix(prefix, result_);
    }
    freqOrder_.applyToCandidates(result_, prefix);
    fillCandidatePayloadPrompts(prefix, result_);
}

const CandidatePayload &PyEngine::getResult() const
{
    return result_;
}

void PyEngine::reset()
{
    inputCodes_.clear();
    result_.clearRows();
}

void PyEngine::reloadMainDictionary()
{
    clearMbLoadState();
    loadDictionary();
}

void PyEngine::adjustFreq(const std::string &code, const std::string &text)
{
    freqOrder_.adjustFreq(code, text);
}

void PyEngine::reloadFreqOrder()
{
    freqOrder_.reload();
}

bool PyEngine::shouldProcessKey(const char *key) const
{
    if (sharedDict_ != nullptr && key != nullptr)
        return sharedDict_->inputCodeView().find(key) != std::string_view::npos;
    return mbTable_.strInputCode().find(key) != std::string::npos;
}

bool PyEngine::isExactDictionaryKey(const std::string &preedit) const
{
    return sharedDict_ != nullptr ? sharedDict_->hasExactCode(preedit) : mbTable_.hasExactCode(preedit);
}

std::size_t PyEngine::minTopScreenPreeditLength() const
{
    return 0;
}

void PyEngine::clearMbLoadState()
{
    mbTable_.clear();
    result_.clearRows();
}

void PyEngine::loadDictionary()
{
    const std::string &relPath = settings::instance().get_pinyinTable();
    if (relPath.empty())
    {
        FREEWB_ERROR("Pinyin table is not set");
        return;
    }

    const std::string path = userFreewbPath() + "/data/mb/" + relPath;
    if (path.empty())
    {
        return;
    }

    if (sharedDict_ != nullptr)
    {
        if (!mbTable_.loadHeaderFromFile(path))
        {
            FREEWB_ERROR("Cannot open pinyin dictionary header: {}", path);
        }
        else
        {
            inputCodes_ = mbTable_.strInputCode();
        }
        return;
    }

    std::ifstream in(path, std::ios::binary);
    if (!in)
    {
        FREEWB_ERROR("Cannot open pinyin dictionary: {}", path);
        return;
    }

    if (!mbTable_.loadFromStream(in, "py attach "))
    {
        mbTable_.clear();
        result_.clearRows();
    }
}

} // namespace freewb
