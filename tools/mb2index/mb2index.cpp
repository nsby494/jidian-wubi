// FreeWB 离线字典索引编译器：.mb -> .fwi (v1)
// 用法: mb2index build <input.mb> <output.fwi>
//       mb2index verify <input.mb> <output.fwi>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32_t kMagic = 0x31494646; // "FWI1"
constexpr uint32_t kVersion = 1;
constexpr uint32_t kHeaderSize = 40;

struct Record
{
    std::string code;
    std::string hz;
};

struct MbFile
{
    std::vector<std::string> fields;
    std::string inputCode;
    uint8_t wildChar = 0;
    uint8_t hasRule = 0;
    std::vector<Record> records;
};

uint32_t readU32(const std::vector<uint8_t> &d, size_t &o)
{
    if (o + 4 > d.size()) throw std::runtime_error("unexpected EOF reading u32");
    uint32_t v = static_cast<uint32_t>(d[o]) | (static_cast<uint32_t>(d[o + 1]) << 8) |
                 (static_cast<uint32_t>(d[o + 2]) << 16) | (static_cast<uint32_t>(d[o + 3]) << 24);
    o += 4;
    return v;
}

std::string readField(const std::vector<uint8_t> &d, size_t &o)
{
    uint32_t n = readU32(d, o);
    if (o + static_cast<size_t>(n) + 1 > d.size()) throw std::runtime_error("unexpected EOF reading field");
    std::string s(reinterpret_cast<const char *>(d.data() + o), n);
    o += static_cast<size_t>(n) + 1; // include trailing NUL
    return s;
}

MbFile parseMb(const std::string &path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("cannot open " + path);
    std::vector<uint8_t> d((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    size_t o = 0;
    MbFile mb;
    for (int i = 0; i < 7; ++i) mb.fields.push_back(readField(d, o));
    uint32_t icl = readU32(d, o);
    if (o + icl + 1 > d.size()) throw std::runtime_error("unexpected EOF reading inputCode");
    mb.inputCode.assign(reinterpret_cast<const char *>(d.data() + o), icl);
    o += icl + 1;
    mb.wildChar = d.at(o++);
    mb.hasRule = d.at(o++);
    if (mb.hasRule)
    {
        for (int ri = 0; ri < 3; ++ri) // iCodeLength_ == 4 -> 3 rule blocks
            o += 2 + 4 * 3;            // iFlag + iWords + 4 cells × 3 bytes
    }
    uint32_t cnt = readU32(d, o);
    mb.records.reserve(cnt);
    for (uint32_t i = 0; i < cnt; ++i)
    {
        uint32_t cl = readU32(d, o);
        if (o + cl > d.size()) throw std::runtime_error("unexpected EOF reading code");
        std::string code(reinterpret_cast<const char *>(d.data() + o), cl ? cl - 1 : 0);
        o += cl;
        uint32_t hl = readU32(d, o);
        if (o + hl > d.size()) throw std::runtime_error("unexpected EOF reading hz");
        std::string hz(reinterpret_cast<const char *>(d.data() + o), hl ? hl - 1 : 0);
        o += hl + 1; // hz bytes (incl NUL) + typ byte
        mb.records.push_back({std::move(code), std::move(hz)});
    }
    if (o != d.size()) throw std::runtime_error("trailing bytes in .mb");
    return mb;
}

bool isSingleUtf8Char(const std::string &s)
{
    size_t i = 0;
    while (i < s.size() && (static_cast<unsigned char>(s[i]) & 0xC0) == 0x80) ++i; // skip continuation
    if (i >= s.size()) return false;
    ++i;
    while (i < s.size() && (static_cast<unsigned char>(s[i]) & 0xC0) == 0x80) ++i;
    return i == s.size();
}

void writeU32(std::ofstream &out, uint32_t v)
{
    char b[4] = {static_cast<char>(v & 0xFF), static_cast<char>((v >> 8) & 0xFF),
                 static_cast<char>((v >> 16) & 0xFF), static_cast<char>((v >> 24) & 0xFF)};
    out.write(b, 4);
}

uint32_t align4(uint32_t v) { return (v + 3U) & ~3U; }

void build(const std::string &mbPath, const std::string &fwiPath)
{
    MbFile mb = parseMb(mbPath);
    const uint32_t n = static_cast<uint32_t>(mb.records.size());
    if (!std::is_sorted(mb.records.begin(), mb.records.end(),
                        [](const Record &a, const Record &b) { return a.code < b.code; }))
        throw std::runtime_error("records are not sorted by code; cannot build mmap index");

    uint32_t poolSize = 0;
    for (const auto &r : mb.records) poolSize += static_cast<uint32_t>(r.code.size() + 1 + r.hz.size() + 1);
    const uint32_t offsetsOffset = kHeaderSize;
    const uint32_t poolOffset = offsetsOffset + (n + 1) * 4;
    const uint32_t singleBitsOffset = align4(poolOffset + poolSize);
    const uint32_t bitsSize = (n + 7) / 8;
    const uint32_t metaOffset = align4(singleBitsOffset + bitsSize);

    std::string meta = "table=" + mb.fields[0] + "\ninfo=" + mb.fields[1] +
                       "\nwildChar=" + std::to_string(mb.wildChar) + "\ninputCode=" + mb.inputCode + "\n";
    const uint32_t metaSize = 4 + static_cast<uint32_t>(meta.size());

    std::ofstream out(fwiPath, std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("cannot create " + fwiPath);
    writeU32(out, kMagic);
    writeU32(out, kVersion);
    writeU32(out, 1); // flags: sorted
    writeU32(out, n);
    writeU32(out, offsetsOffset);
    writeU32(out, poolOffset);
    writeU32(out, poolSize);
    writeU32(out, singleBitsOffset);
    writeU32(out, metaOffset);
    writeU32(out, metaSize);

    uint32_t off = poolOffset;
    for (uint32_t i = 0; i < n; ++i)
    {
        writeU32(out, off);
        off += static_cast<uint32_t>(mb.records[i].code.size() + 1 + mb.records[i].hz.size() + 1);
    }
    writeU32(out, off); // sentinel

    for (const auto &r : mb.records)
    {
        out.write(r.code.data(), static_cast<std::streamsize>(r.code.size() + 1));
        out.write(r.hz.data(), static_cast<std::streamsize>(r.hz.size() + 1));
    }
    while (static_cast<uint32_t>(out.tellp()) < singleBitsOffset) out.put(0);

    std::vector<uint8_t> bits(bitsSize, 0);
    for (uint32_t i = 0; i < n; ++i)
        if (isSingleUtf8Char(mb.records[i].hz)) bits[i / 8] |= static_cast<uint8_t>(1U << (i % 8));
    out.write(reinterpret_cast<const char *>(bits.data()), static_cast<std::streamsize>(bits.size()));
    while (static_cast<uint32_t>(out.tellp()) < metaOffset) out.put(0);

    writeU32(out, static_cast<uint32_t>(meta.size()));
    out.write(meta.data(), static_cast<std::streamsize>(meta.size()));
    out.close();

    std::cout << "built " << fwiPath << ": records=" << n << " pool=" << poolSize
              << " bytes=" << metaOffset + metaSize << "\n";
}

struct FwiView
{
    std::vector<uint8_t> d;
    uint32_t n = 0, offOff = 0, poolOff = 0, bitsOff = 0, metaOff = 0, metaSize = 0;
    uint32_t offsetAt(uint32_t i) const
    {
        const uint8_t *p = d.data() + offOff + i * 4;
        return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) |
               (static_cast<uint32_t>(p[2]) << 16) | (static_cast<uint32_t>(p[3]) << 24);
    }
    std::string strAt(uint32_t off) const
    {
        return std::string(reinterpret_cast<const char *>(d.data() + off));
    }
};

FwiView loadFwi(const std::string &path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("cannot open " + path);
    FwiView v;
    v.d.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    size_t o = 0;
    auto u32 = [&]() { return readU32(v.d, o); };
    uint32_t magic = u32(), version = u32();
    if (magic != kMagic || version != kVersion) throw std::runtime_error("invalid .fwi header");
    (void)u32(); // flags
    v.n = u32();
    v.offOff = u32();
    v.poolOff = u32();
    (void)u32(); // poolSize
    v.bitsOff = u32();
    v.metaOff = u32();
    v.metaSize = u32();
    if (v.d.size() < v.metaOff + v.metaSize) throw std::runtime_error("truncated .fwi");
    return v;
}

void verify(const std::string &mbPath, const std::string &fwiPath)
{
    MbFile mb = parseMb(mbPath);
    FwiView fwi = loadFwi(fwiPath);
    if (mb.records.size() != fwi.n) throw std::runtime_error("record count mismatch");
    uint32_t bitsSize = (fwi.n + 7) / 8;
    for (uint32_t i = 0; i < fwi.n; ++i)
    {
        uint32_t off = fwi.offsetAt(i);
        std::string code = fwi.strAt(off);
        std::string hz = fwi.strAt(off + code.size() + 1);
        if (code != mb.records[i].code || hz != mb.records[i].hz)
            throw std::runtime_error("record mismatch at index " + std::to_string(i));
        bool bit = (fwi.d[fwi.bitsOff + i / 8] & (1U << (i % 8))) != 0;
        if (bit != isSingleUtf8Char(hz)) throw std::runtime_error("bitset mismatch at " + std::to_string(i));
        if (i + 1 < fwi.n && fwi.offsetAt(i + 1) != off + code.size() + 1 + hz.size() + 1)
            throw std::runtime_error("offset gap at " + std::to_string(i));
    }
    (void)bitsSize;
    std::cout << "verify OK: " << fwi.n << " records identical\n";
}
} // namespace

int main(int argc, char **argv)
{
    try
    {
        if (argc != 4)
        {
            std::cerr << "用法: mb2index build|verify <input.mb> <output.fwi>\n";
            return 2;
        }
        std::string mode = argv[1];
        if (mode == "build") build(argv[2], argv[3]);
        else if (mode == "verify") verify(argv[2], argv[3]);
        else { std::cerr << "未知模式: " << mode << "\n"; return 2; }
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "错误: " << e.what() << "\n";
        return 1;
    }
}
