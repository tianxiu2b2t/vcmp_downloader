#include "text.h"

#include <cstdio>
#include <cstdint>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#else
#include <cerrno>
#include <iconv.h>
#endif

namespace vcmpbot {

bool is_valid_utf8(const std::string& s) {
    const unsigned char* p = (const unsigned char*)s.data();
    size_t n = s.size();
    size_t i = 0;
    while (i < n) {
        unsigned char c = p[i];
        if (c < 0x80) { ++i; continue; }
        size_t extra = 0;
        uint32_t cp = 0;
        if ((c & 0xE0) == 0xC0) { extra = 1; cp = c & 0x1F; }
        else if ((c & 0xF0) == 0xE0) { extra = 2; cp = c & 0x0F; }
        else if ((c & 0xF8) == 0xF0) { extra = 3; cp = c & 0x07; }
        else return false;
        if (i + extra >= n) return false;
        for (size_t j = 1; j <= extra; ++j) {
            unsigned char cc = p[i + j];
            if ((cc & 0xC0) != 0x80) return false;
            cp = (cp << 6) | (cc & 0x3F);
        }
        if (extra == 1 && cp < 0x80) return false;
        if (extra == 2 && (cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF))) return false;
        if (extra == 3 && (cp < 0x10000 || cp > 0x10FFFF)) return false;
        i += extra + 1;
    }
    return true;
}

static std::string escape_bytes(const std::string& s) {
    static const char* digits = "0123456789abcdef";
    std::string out;
    out.reserve(s.size() * 4);
    for (unsigned char c : s) {
        if (c >= 0x20 && c < 0x7f && c != '\\') {
            out.push_back((char)c);
        } else if (c == '\\') {
            out += "\\\\";
        } else {
            out += "\\x";
            out.push_back(digits[c >> 4]);
            out.push_back(digits[c & 15]);
        }
    }
    return out;
}

#ifndef _WIN32
static std::string iconv_convert(const std::string& raw, const char* from) {
    iconv_t cd = iconv_open("UTF-8", from);
    if (cd == (iconv_t)-1) return std::string();
    std::string out;
    std::vector<char> buf(4096);
    char* inbuf = const_cast<char*>(raw.data());
    size_t inleft = raw.size();
    while (inleft > 0) {
        char* outbuf = buf.data();
        size_t outleft = buf.size();
        size_t r = iconv(cd, &inbuf, &inleft, &outbuf, &outleft);
        out.append(buf.data(), buf.size() - outleft);
        if (r == (size_t)-1) {
            if (errno == E2BIG) continue;
            iconv_close(cd);
            return std::string();
        }
    }
    iconv_close(cd);
    return out;
}
#endif

std::string to_utf8_lossy(const std::string& raw) {
    if (is_valid_utf8(raw)) return raw;
#ifdef _WIN32
    int wlen = MultiByteToWideChar(936, 0, raw.data(), (int)raw.size(), NULL, 0);
    if (wlen > 0) {
        std::wstring wide((size_t)wlen, L'\0');
        MultiByteToWideChar(936, 0, raw.data(), (int)raw.size(), &wide[0], wlen);
        int n = WideCharToMultiByte(CP_UTF8, 0, wide.data(), wlen, NULL, 0, NULL, NULL);
        if (n > 0) {
            std::string out((size_t)n, '\0');
            WideCharToMultiByte(CP_UTF8, 0, wide.data(), wlen, &out[0], n, NULL, NULL);
            return out;
        }
    }
#else
    std::string gbk = iconv_convert(raw, "GBK");
    if (!gbk.empty()) return gbk;
#endif
    return escape_bytes(raw);
}

std::string escape_for_log(const std::string& utf8) {
    std::string out;
    out.reserve(utf8.size() + 8);
    for (unsigned char c : utf8) {
        if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (c < 0x20 || c == 0x7f) {
            static const char* digits = "0123456789abcdef";
            out += "\\x";
            out.push_back(digits[c >> 4]);
            out.push_back(digits[c & 15]);
        } else {
            out.push_back((char)c);
        }
    }
    return out;
}

std::string json_escape(const std::string& utf8) {
    std::string out;
    out.reserve(utf8.size() + 8);
    for (unsigned char c : utf8) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20 || c == 0x7f) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", (unsigned)c);
                    out += buf;
                } else {
                    out.push_back((char)c);
                }
        }
    }
    return out;
}

} // namespace vcmpbot
