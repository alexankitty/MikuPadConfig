// docs/RE/keyconfig.md#ps4-controller-in-mikupadconfig.
#include "ps4art.h"

#include <cstdint>
#include <cstring>
#include <iterator>

namespace ps4art {

namespace {

const char* const LAYERS[] = {"ctrl_02", "config_ctrl", "config_ctrl_cursor", "config_list", "config_list_cursor01", "config_list_cursor02", "config_list_none", "config_txt01", "config_txt02"};

struct Reader {
    const std::string& d;
    bool ok = true;
    bool range(uint64_t at, uint64_t n) { return ok = ok && at <= d.size() && n <= d.size() - at; }
    uint32_t u32(uint64_t at) {
        uint32_t v = 0;
        if (range(at, 4)) std::memcpy(&v, d.data() + at, 4);
        return v;
    }
    const char* str(uint64_t at) {
        const uint32_t o = u32(at);
        if (!ok || !range(o, 1) || !std::memchr(d.data() + o, 0, d.size() - o)) ok = false;
        return ok ? d.data() + o : "";
    }
};

constexpr uint8_t FT_KEY[16] = {0x13, 0x72, 0xd5, 0x7b, 0x6e, 0x9e, 0x31, 0xeb, 0xa2, 0x39, 0xb8, 0x3c, 0x15, 0x57, 0xc6, 0xbb};

uint32_t be32(const uint8_t* p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }

constexpr uint8_t mul(uint8_t a, uint8_t b) {
    uint8_t p = 0;
    for (; b; b >>= 1, a = uint8_t(a << 1 ^ (a & 0x80 ? 0x1b : 0)))
        if (b & 1) p ^= a;
    return p;
}

struct Boxes {
    uint8_t s[256] = {}, inv[256] = {};
    Boxes() {
        uint8_t p = 1, q = 1;
        do {
            p = uint8_t(p ^ mul(p, 2));
            q ^= uint8_t(q << 1);
            q ^= uint8_t(q << 2);
            q ^= uint8_t(q << 4);
            q ^= q & 0x80 ? 0x09 : 0;
            auto rot = [&](int n) { return uint8_t(q << n | q >> (8 - n)); };
            s[p] = uint8_t(q ^ rot(1) ^ rot(2) ^ rot(3) ^ rot(4) ^ 0x63);
        } while (p != 1);
        s[0] = 0x63;
        for (int i = 0; i < 256; i++) inv[s[i]] = uint8_t(i);
    }
};

std::string decrypt(const uint8_t* iv, const uint8_t* data, size_t n) {
    static const Boxes box;
    uint8_t key[176];
    std::memcpy(key, FT_KEY, 16);
    for (int i = 16, rcon = 1; i < 176; i += 4) {
        uint8_t t[4] = {key[i - 4], key[i - 3], key[i - 2], key[i - 1]};
        if (i % 16 == 0) {
            const uint8_t first = t[0];
            t[0] = uint8_t(box.s[t[1]] ^ rcon), t[1] = box.s[t[2]], t[2] = box.s[t[3]], t[3] = box.s[first];
            rcon = mul(uint8_t(rcon), 2);
        }
        for (int k = 0; k < 4; k++) key[i + k] = key[i + k - 16] ^ t[k];
    }
    std::string out(n, '\0');
    for (size_t at = 0; at + 16 <= n; at += 16) {
        uint8_t b[16], t[16];
        for (int k = 0; k < 16; k++) b[k] = data[at + k] ^ key[160 + k];
        for (int round = 9; round >= 0; round--) {
            for (int k = 0; k < 16; k++) t[(k + 4 * (k % 4)) % 16] = b[k];
            for (int k = 0; k < 16; k++) t[k] = box.inv[t[k]] ^ key[round * 16 + k];
            for (int k = 0; k < 16; k++) {
                const uint8_t* c = t + k / 4 * 4;
                b[k] = round ? mul(c[k % 4], 14) ^ mul(c[(k + 1) % 4], 11) ^ mul(c[(k + 2) % 4], 13) ^ mul(c[(k + 3) % 4], 9) : t[k];
            }
        }
        for (int k = 0; k < 16; k++) out[at + k] = char(b[k] ^ (at ? data[at + k - 16] : iv[k]));
    }
    return out;
}

bool entry_ok(const std::string& header, size_t at, uint64_t file_size, bool flags) {
    while (at < header.size()) {
        const size_t end = header.find('\0', at);
        if (end == std::string::npos || end == at || header.size() - end < (flags ? 17 : 9)) return false;
        const auto* e = reinterpret_cast<const uint8_t*>(header.data()) + end + 1;
        const uint64_t size = be32(e + 4);
        if (header.compare(at, end - at, "spr_ps4_custom.bin") == 0) return size != 0 && be32(e) + size <= file_size;
        at = end + 1 + (flags ? 16 : header.compare(0, 4, "FArC") == 0 ? 12 : 8);
    }
    return false;
}

}  // namespace

bool aet_ok(const std::string& file) {
    Reader r{file};
    const uint32_t scene = r.u32(0);
    if (!scene || !r.range(scene, 0x40)) return false;
    const uint32_t comps = r.u32(scene + 0x20), comp = r.u32(scene + 0x24), videos = r.u32(scene + 0x28), video = r.u32(scene + 0x2c);
    if (!comps || !r.range(comp, uint64_t(comps) * 8) || !r.range(video, uint64_t(videos) * 0x14)) return false;
    bool found[std::size(LAYERS)] = {}, ps4 = false;
    for (uint32_t c = 0; c < comps && r.ok; c++) {
        const uint32_t n = r.u32(comp + c * 8), at = r.u32(comp + c * 8 + 4);
        if (!r.range(at, uint64_t(n) * 0x30)) return false;
        for (uint32_t i = 0; i < n && r.ok; i++) {
            const char* name = r.str(at + i * 0x30);
            if (c + 1 < comps) continue;
            for (size_t k = 0; k < std::size(LAYERS); k++) found[k] |= std::strcmp(name, LAYERS[k]) == 0;
        }
    }
    for (uint32_t v = 0; v < videos && r.ok; v++) {
        const uint32_t n = r.u32(video + v * 0x14 + 0xc), at = r.u32(video + v * 0x14 + 0x10);
        for (uint32_t i = 0; i < n && r.ok; i++) ps4 |= std::strcmp(r.str(at + i * 8), "PS4_CUSTOM_CNT_BASE") == 0;
    }
    for (bool f : found) r.ok = r.ok && f;
    return r.ok && ps4;
}

bool farc_ok(const std::string& file) {
    const auto* d = reinterpret_cast<const uint8_t*>(file.data());
    if (file.size() < 0x20) return false;
    const uint64_t end = uint64_t(be32(d + 4)) + 8;
    if (end >= file.size()) return false;
    if (file.compare(0, 4, "FArc") == 0 || file.compare(0, 4, "FArC") == 0) return entry_ok(file.substr(0, end), 12, file.size(), false);
    if (file.compare(0, 4, "FARC") != 0 || end < 0x30) return false;
    if (!(be32(d + 8) & 4)) return entry_ok(file.substr(0x10, end - 0x10), 16, file.size(), true);
    return entry_ok(decrypt(d + 0x10, d + 0x20, (end - 0x20) & ~uint64_t(15)), 16, file.size(), true);
}

}  // namespace ps4art
