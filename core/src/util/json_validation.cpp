#include "core/util/json_validation.h"
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <set>

namespace bc {
namespace {
struct Parser {
    const std::string& text;
    size_t p = 0;
    void ws() { while (p < text.size() && (text[p] == ' ' || text[p] == '\n' || text[p] == '\r' || text[p] == '\t')) ++p; }
    bool take(char c) { ws(); if (p == text.size() || text[p] != c) return false; ++p; return true; }
    bool string(std::string* key = nullptr) {
        if (!take('"')) return false;
        std::string value;
        while (p < text.size()) {
            unsigned char c = text[p++];
            if (c == '"') { if (key) *key = value; return true; }
            if (c < 32) return false;
            if (c == '\\') {
                if (p == text.size()) return false;
                c = text[p++];
                if (c == 'u') {
                    unsigned int code = 0;
                    for (int i = 0; i < 4; ++i) {
                        if (p == text.size() || !std::isxdigit(static_cast<unsigned char>(text[p]))) return false;
                        const char h = text[p++];
                        code = code * 16 + (h <= '9' ? h - '0' : (h | 32) - 'a' + 10);
                    }
                    // Keys in our schemas are ASCII; normalize escaped ASCII
                    // so duplicate keys cannot bypass validation.
                    if (code < 128) value += char(code);
                    else value += "\\u" + std::to_string(code);
                    continue;
                }
                if (std::string("\"\\/bfnrt").find(c) == std::string::npos) return false;
            }
            value += char(c);
        }
        return false;
    }
    bool value(int depth = 0) {
        ws();
        if (p == text.size() || depth > 64) return false;
        if (text[p] == '"') return string();
        if (take('{')) {
            std::set<std::string> keys;
            if (take('}')) return true;
            do {
                std::string key;
                if (!string(&key) || !keys.insert(key).second || !take(':') || !value(depth + 1)) return false;
                if (take('}')) return true;
            } while (take(','));
            return false;
        }
        if (take('[')) {
            if (take(']')) return true;
            do { if (!value(depth + 1)) return false; if (take(']')) return true; } while (take(','));
            return false;
        }
        for (const char* literal : {"true", "false", "null"}) {
            const std::string word(literal);
            if (text.compare(p, word.size(), word) == 0) { p += word.size(); return true; }
        }
        const size_t start = p;
        if (text[p] == '-') ++p;
        if (p == text.size()) return false;
        auto digit = [&] { return p < text.size() && text[p] >= '0' && text[p] <= '9'; };
        if (text[p] == '0') ++p;
        else { if (!digit()) return false; while (digit()) ++p; }
        if (p < text.size() && text[p] == '.') { ++p; if (!digit()) return false; while (digit()) ++p; }
        if (p < text.size() && (text[p] == 'e' || text[p] == 'E')) {
            ++p; if (p < text.size() && (text[p] == '+' || text[p] == '-')) ++p;
            if (!digit()) return false; while (digit()) ++p;
        }
        return std::isfinite(std::strtod(text.substr(start, p - start).c_str(), nullptr));
    }
};
}
bool validJsonDocument(const std::string& text) {
    Parser parser{text};
    if (text.compare(0, 3, "\xef\xbb\xbf") == 0) parser.p = 3;
    if (!parser.value()) return false;
    parser.ws();
    return parser.p == text.size();
}
}
