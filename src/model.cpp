// 1.0.6 FUN_001cb030 / FUN_001cb1a0, MM+ PC FUN_1401db160 / FUN_1401dbd70;
// docs/RE/keyconfig.md#mikupadconfig.
#include "model.h"

#include <cstring>
#include <map>
#include <set>

namespace model {

const uint8_t PAD_DEFAULT[PHYS] = {4, 5, 4, 5, 19, 7, 19, 4, 19, 5, 19, 6, 0, 2, 1, 3, 3, 2, 0, 1};

const uint8_t SLOT_GROUP[SLOTS] = {0,  0,  1,  1,  2,  2,  3,  3,  4,  4,  4,  4,  5,
                                   5,  5,  5,  6,  6,  7,  7,  8,  8,  9,  9,  10, 10,
                                   11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 16, 16};

const char* const PHYS_NAMES[PHYS] = {
    "l",           "r",           "zl",          "zr",           "lstick_up",
    "lstick_right", "lstick_down", "lstick_left", "rstick_up",    "rstick_right",
    "rstick_down", "rstick_left", "dpad_up",     "dpad_down",    "dpad_left",
    "dpad_right",  "face_right",  "face_down",   "face_up",      "face_left"};

const char* const FUNCTION_NAMES[FUNCTIONS] = {
    "triangle",        "square",          "cross",
    "circle",          "slide_l",         "slide_r",
    "slide_l_rstick",  "slide_r_lstick",  "triangle_square",
    "triangle_cross",  "triangle_circle", "square_cross",
    "square_circle",   "cross_circle",    "triangle_square_cross",
    "triangle_square_circle", "triangle_cross_circle", "square_cross_circle",
    "all",             "none"};

const uint16_t PHYS_ID[PHYS] = {11, 12, 13, 14, 152, 155, 153, 154, 156, 159,
                                157, 158, 3,  4,  5,   6,   9,   10,  8,   7};

static constexpr uint64_t pad_ids_word(int w) {
    uint64_t m = 0;
    for (int id = 3; id <= 161; id++)
        if ((id <= 17 || id >= 152) && id / 64 == w) m |= uint64_t(1) << (id % 64);
    return m;
}
const uint64_t PAD_IDS[3] = {pad_ids_word(0), pad_ids_word(1), pad_ids_word(2)};

static const std::vector<uint8_t> BUTTON_SLOTS[8] = {
    {6, 7, 20, 21, 24, 25, 26, 27, 30, 31, 32, 33, 34, 35, 36, 37},
    {4, 5, 18, 19, 22, 23, 26, 27, 28, 29, 32, 33, 34, 35, 36, 37},
    {0, 1, 16, 17, 18, 19, 20, 21, 28, 29, 30, 31, 32, 33, 36, 37},
    {2, 3, 16, 17, 22, 23, 24, 25, 28, 29, 30, 31, 34, 35, 36, 37},
    {8, 9, 10, 11},
    {12, 13, 14, 15},
    {8, 9, 10, 11},
    {12, 13, 14, 15},
};

int function_group(uint8_t f) {
    if (f <= 3) return f;
    if (f == 4 || f == 6) return 4;
    if (f == 5 || f == 7) return 5;
    if (f >= 8 && f <= 18) return f - 2;
    return -1;
}

uint64_t button_mask(uint32_t b) {
    if (b >= 8) return 0;
    uint64_t m = 0;
    for (uint8_t s : BUTTON_SLOTS[b]) m |= uint64_t(1) << s;
    return m;
}

void assign_slots(const uint8_t pad[PHYS], uint8_t out[PHYS]) {
    int used[GROUPS] = {};
    for (int p = 0; p < PHYS; p++) {
        out[p] = NO_SLOT;
        int g = function_group(pad[p]);
        if (g < 0) continue;
        uint8_t slots[4];
        int n = 0;
        for (int s = 0; s < SLOTS; s++)
            if (SLOT_GROUP[s] == g) slots[n++] = uint8_t(s);
        out[p] = slots[used[g] % n];
        used[g]++;
    }
}

static bool has(const uint64_t down[3], uint16_t id) { return (down[id / 64] >> (id % 64)) & 1; }

uint32_t held_inputs(const uint64_t down[3], bool rstick_down) {
    uint32_t held = 0;
    for (int p = 0; p < PHYS; p++) {
        bool on = p == RSTICK_DOWN ? rstick_down : has(down, PHYS_ID[p]);
        if (on) held |= 1u << p;
    }
    return held;
}

uint64_t slots_held(const uint8_t slots[PHYS], uint32_t held) {
    uint64_t m = 0;
    for (int p = 0; p < PHYS; p++)
        if ((held >> p & 1) && slots[p] != NO_SLOT) m |= uint64_t(1) << slots[p];
    return m;
}

uint64_t fresh_slots(const uint8_t slots[PHYS], uint32_t held, uint32_t prev_held) {
    return slots_held(slots, held & ~prev_held);
}

std::string describe(const uint8_t pad[PHYS]) {
    std::string s;
    for (int p = 0; p < PHYS; p++) {
        if (p) s += ' ';
        s += PHYS_NAMES[p];
        s += '=';
        s += pad[p] < FUNCTIONS ? FUNCTION_NAMES[pad[p]] : "?";
    }
    return s;
}

int phys_index(const std::string& name) {
    for (int p = 0; p < PHYS; p++)
        if (name == PHYS_NAMES[p]) return p;
    return -1;
}

int function_index(const std::string& name) {
    for (int f = 0; f < FUNCTIONS; f++)
        if (name == FUNCTION_NAMES[f]) return f;
    return -1;
}

// docs/RE/keyconfig.md#mikupadconfig.
namespace {

struct Value {
    enum Kind { STRING, BOOL, OTHER } kind = OTHER;
    std::string str;
    bool b = false;
    std::string raw;
};

struct Parser {
    const std::string& t;
    size_t i = 0;
    std::string err;
    explicit Parser(const std::string& text) : t(text) {}

    bool eof() const { return i >= t.size(); }
    char peek(size_t k = 0) const { return i + k < t.size() ? t[i + k] : '\0'; }
    void ws() {
        while (!eof() && (peek() == ' ' || peek() == '\t')) i++;
    }
    void comment() {
        if (peek() == '#')
            while (!eof() && peek() != '\n') i++;
    }
    bool fail(const char* m) {
        if (err.empty()) err = m;
        return false;
    }
    void skip_all() {
        for (;;) {
            ws();
            comment();
            if (peek() == '\r' || peek() == '\n') {
                i++;
                continue;
            }
            return;
        }
    }
    size_t closing(char q) const {
        if (t.compare(i, 3, std::string(3, q)) != 0) return 0;
        size_t n = 3;
        while (n < 5 && peek(n) == q) n++;
        return n;
    }
    bool hex_escape(size_t n, std::string& out) {
        uint32_t cp = 0;
        for (size_t k = 0; k < n; k++) {
            char h = peek();
            int d = h >= '0' && h <= '9' ? h - '0' : h >= 'a' && h <= 'f' ? h - 'a' + 10 : h >= 'A' && h <= 'F' ? h - 'A' + 10 : -1;
            if (d < 0) return fail("bad unicode escape");
            cp = cp << 4 | uint32_t(d);
            i++;
        }
        if (cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff)) return fail("bad unicode escape");
        if (cp < 0x80) out += char(cp);
        else if (cp < 0x800) {
            out += char(0xc0 | cp >> 6);
            out += char(0x80 | (cp & 0x3f));
        } else if (cp < 0x10000) {
            out += char(0xe0 | cp >> 12);
            out += char(0x80 | ((cp >> 6) & 0x3f));
            out += char(0x80 | (cp & 0x3f));
        } else {
            out += char(0xf0 | cp >> 18);
            out += char(0x80 | ((cp >> 12) & 0x3f));
            out += char(0x80 | ((cp >> 6) & 0x3f));
            out += char(0x80 | (cp & 0x3f));
        }
        return true;
    }
    bool basic_string(std::string& out) {
        bool multi = t.compare(i, 3, "\"\"\"") == 0;
        i += multi ? 3 : 1;
        if (multi && peek() == '\r' && peek(1) == '\n') i++;
        if (multi && peek() == '\n') i++;
        for (;;) {
            if (eof()) return fail("unterminated string");
            char c = t[i];
            if (multi) {
                if (size_t n = closing('"')) {
                    out.append(n - 3, '"');
                    i += n;
                    return true;
                }
            } else if (c == '"') {
                i++;
                return true;
            }
            if (!multi && c == '\n') return fail("unterminated string");
            if (c == '\\') {
                i++;
                if (eof()) return fail("unterminated string");
                char e = t[i++];
                switch (e) {
                    case 'b': out += '\b'; break;
                    case 'e': out += '\x1b'; break;
                    case 'f': out += '\f'; break;
                    case 'n': out += '\n'; break;
                    case 't': out += '\t'; break;
                    case 'r': out += '\r'; break;
                    case '"': out += '"'; break;
                    case '\\': out += '\\'; break;
                    case 'x':
                        if (!hex_escape(2, out)) return false;
                        break;
                    case 'u':
                        if (!hex_escape(4, out)) return false;
                        break;
                    case 'U':
                        if (!hex_escape(8, out)) return false;
                        break;
                    default:
                        if (multi && (e == '\n' || e == '\r' || e == ' ' || e == '\t')) {
                            i--;
                            while (!eof() && (peek() == ' ' || peek() == '\t')) i++;
                            if (peek() == '\r') i++;
                            if (peek() != '\n') return fail("bad escape");
                            while (!eof() && (peek() == ' ' || peek() == '\n' || peek() == '\r' || peek() == '\t')) i++;
                            break;
                        }
                        return fail("bad escape");
                }
                continue;
            }
            out += c;
            i++;
        }
    }
    bool literal_string(std::string& out) {
        bool multi = t.compare(i, 3, "'''") == 0;
        i += multi ? 3 : 1;
        if (multi && peek() == '\r' && peek(1) == '\n') i++;
        if (multi && peek() == '\n') i++;
        for (;;) {
            if (eof()) return fail("unterminated string");
            if (multi) {
                if (size_t n = closing('\'')) {
                    out.append(n - 3, '\'');
                    i += n;
                    return true;
                }
            } else if (peek() == '\'') {
                i++;
                return true;
            }
            if (!multi && peek() == '\n') return fail("unterminated string");
            out += t[i++];
        }
    }
    bool value(Value& v) {
        size_t start = i;
        char c = peek();
        if (c == '"') {
            v.kind = Value::STRING;
            if (!basic_string(v.str)) return false;
        } else if (c == '\'') {
            v.kind = Value::STRING;
            if (!literal_string(v.str)) return false;
        } else if (c == '[') {
            i++;
            for (;;) {
                skip_all();
                if (eof()) return fail("unterminated array");
                if (peek() == ']') {
                    i++;
                    break;
                }
                Value e;
                if (!value(e)) return false;
                skip_all();
                if (peek() == ',') i++;
                else if (peek() != ']') return fail("expected , or ]");
            }
        } else if (c == '{') {
            i++;
            for (;;) {
                skip_all();
                if (eof()) return fail("unterminated inline table");
                if (peek() == '}') {
                    i++;
                    break;
                }
                std::string k;
                if (!key(k)) return false;
                ws();
                if (peek() != '=') return fail("expected =");
                i++;
                ws();
                Value e;
                if (!value(e)) return false;
                skip_all();
                if (peek() == ',') i++;
                else if (peek() != '}') return fail("expected , or }");
            }
        } else {
            while (!eof() && std::strchr(" \t\r\n#,]}", peek()) == nullptr) i++;
            if (i - start == 10 && peek() == ' ' && std::isdigit(static_cast<unsigned char>(peek(1))) &&
                t[start + 4] == '-' && t[start + 7] == '-') {
                i++;
                while (!eof() && std::strchr(" \t\r\n#,]}", peek()) == nullptr) i++;
            }
            std::string tok = t.substr(start, i - start);
            if (tok.empty()) return fail("missing value");
            if (tok == "true" || tok == "false") {
                v.kind = Value::BOOL;
                v.b = tok == "true";
            } else {
                bool ok = true;
                for (char ch : tok)
                    if (!(std::isalnum(static_cast<unsigned char>(ch)) || std::strchr("+-._: ", ch))) ok = false;
                if (!ok) return fail("bad value");
            }
        }
        v.raw = t.substr(start, i - start);
        return true;
    }
    bool key(std::string& k) {
        for (;;) {
            ws();
            std::string part;
            if (peek() == '"') {
                if (!basic_string(part)) return false;
            } else if (peek() == '\'') {
                if (!literal_string(part)) return false;
            } else {
                while (!eof() && (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_' || peek() == '-'))
                    part += t[i++];
                if (part.empty()) return fail("bad key");
            }
            k += part;
            ws();
            if (peek() != '.') return true;
            k += '.';
            i++;
        }
    }
    bool line_end() {
        ws();
        comment();
        if (eof()) return true;
        if (peek() == '\r') i++;
        if (peek() != '\n') return fail("expected newline");
        i++;
        return true;
    }
};

}  // namespace

bool parse_config(const std::string& text, Settings& out, std::string& err) {
    std::memcpy(out.pad, PAD_DEFAULT, PHYS);
    out.log_input = false;
    out.rejected.clear();
    Parser p(text);
    if (text.compare(0, 3, "\xef\xbb\xbf") == 0) p.i = 3;
    std::string table;
    std::set<std::string> tables, keys;
    while (true) {
        p.skip_all();
        if (p.eof()) break;
        if (p.peek() == '[') {
            bool array = p.peek(1) == '[';
            p.i += array ? 2 : 1;
            std::string name;
            if (!p.key(name)) break;
            p.ws();
            if (p.peek() != ']' || (array && p.peek(1) != ']')) {
                p.fail("unterminated table header");
                break;
            }
            p.i += array ? 2 : 1;
            if (!p.line_end()) break;
            if (!array && !tables.insert(name).second) {
                p.fail("duplicate table");
                break;
            }
            if (!array && keys.count(name)) {
                p.fail("duplicate key");
                break;
            }
            table = name;
            continue;
        }
        std::string k;
        if (!p.key(k)) break;
        if (p.peek() != '=') {
            p.fail("expected =");
            break;
        }
        p.i++;
        p.ws();
        Value v;
        if (!p.value(v)) break;
        if (!p.line_end()) break;
        std::string full = table.empty() ? k : table + "." + k;
        if (!keys.insert(full).second) {
            p.fail("duplicate key");
            break;
        }
        if (table == "pad") {
            int ph = phys_index(k);
            int f = v.kind == Value::STRING ? function_index(v.str) : -1;
            if (ph >= 0 && f >= 0) out.pad[ph] = uint8_t(f);
            else out.rejected.push_back("pad." + k + " = " + v.raw);
        } else if (table.empty()) {
            if (k == "log_input") out.log_input = v.kind == Value::BOOL && v.b;
            else if (k == "pad") out.rejected.push_back("pad = " + v.raw);
        }
    }
    if (!p.err.empty()) {
        size_t line = 1;
        for (size_t j = 0; j < p.i && j < text.size(); j++) line += text[j] == '\n';
        err = p.err + " at line " + std::to_string(line);
        return false;
    }
    return true;
}

std::string rewrite_pad(const std::string& with_bom, const uint8_t pad[PHYS]) {
    const char* bom = "\xef\xbb\xbf";
    bool has_bom = with_bom.compare(0, 3, bom) == 0;
    const std::string text = has_bom ? with_bom.substr(3) : with_bom;
    std::string nl = text.find("\r\n") != std::string::npos ? "\r\n" : "\n";
    std::vector<std::string> lines;
    size_t s = 0;
    while (s < text.size()) {
        size_t e = text.find('\n', s);
        if (e == std::string::npos) e = text.size();
        std::string l = text.substr(s, e - s);
        if (!l.empty() && l.back() == '\r') l.pop_back();
        lines.push_back(l);
        s = e + 1;
    }
    bool trailing_nl = !text.empty() && text.back() == '\n';
    auto trim_start = [](const std::string& l) { return l.find_first_not_of(" \t"); };
    auto entry = [&](int p) { return std::string(PHYS_NAMES[p]) + " = \"" + FUNCTION_NAMES[pad[p]] + "\""; };

    int header = -1, end = int(lines.size());
    for (int n = 0; n < int(lines.size()); n++) {
        size_t a = trim_start(lines[n]);
        if (a == std::string::npos || lines[n][a] != '[') continue;
        if (header >= 0) {
            end = n;
            break;
        }
        size_t b = lines[n].find(']', a);
        std::string name = b == std::string::npos ? "" : lines[n].substr(a + 1, b - a - 1);
        while (!name.empty() && (name.back() == ' ' || name.back() == '\t')) name.pop_back();
        while (!name.empty() && (name.front() == ' ' || name.front() == '\t')) name.erase(0, 1);
        if (name == "pad" && lines[n].compare(a, 2, "[[") != 0) header = n;
    }
    std::vector<std::string> out;
    if (header < 0) {
        out = lines;
        while (!out.empty() && out.back().empty()) out.pop_back();
        out.push_back("");
        out.push_back("[pad]");
        for (int p = 0; p < PHYS; p++) out.push_back(entry(p));
    } else {
        bool seen[PHYS] = {};
        int last = header;
        for (int n = 0; n < int(lines.size()); n++) {
            if (n <= header || n >= end) continue;
            std::string& l = lines[n];
            size_t a = trim_start(l);
            if (a == std::string::npos || l[a] == '#') continue;
            last = n;
            Parser kp(l);
            kp.i = a;
            std::string k;
            if (!kp.key(k) || kp.peek() != '=') continue;
            int ph = phys_index(k);
            if (ph < 0) continue;
            size_t eq = kp.i;
            kp.i++;
            kp.ws();
            size_t vstart = kp.i;
            Value v;
            if (!kp.value(v)) continue;
            std::string rest = l.substr(kp.i);
            std::string lead = l.substr(0, vstart);
            (void)eq;
            l = lead + "\"" + FUNCTION_NAMES[pad[ph]] + "\"" + rest;
            seen[ph] = true;
        }
        for (int n = 0; n <= last; n++) out.push_back(lines[n]);
        for (int p = 0; p < PHYS; p++)
            if (!seen[p]) out.push_back(entry(p));
        for (int n = last + 1; n < int(lines.size()); n++) out.push_back(lines[n]);
    }
    std::string r = has_bom ? bom : "";
    for (size_t n = 0; n < out.size(); n++) {
        r += out[n];
        if (n + 1 < out.size() || trailing_nl || header < 0) r += nl;
    }
    return r;
}

}  // namespace model
