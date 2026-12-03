#pragma once

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace oscad {

// Paths travel through this code, and to and from Python, as UTF-8
// std::strings. std::filesystem's narrow-string conversions, fstream opened
// from a narrow string and getenv() all use the ANSI code page on Windows
// instead, so a folder named in Cyrillic was "not found" there (BelfrySCAD
// #1185). Convert at every point where one becomes the other. Elsewhere the
// narrow encoding is UTF-8 already and these cost a copy.

inline std::filesystem::path pathFromUtf8(std::string_view s) {
    return std::filesystem::path(std::u8string(s.begin(), s.end()));
}

inline std::string utf8FromPath(const std::filesystem::path& p) {
    const std::u8string u = p.u8string();
    return std::string(u.begin(), u.end());
}

inline std::string utf8GenericFromPath(const std::filesystem::path& p) {
    const std::u8string u = p.generic_u8string();
    return std::string(u.begin(), u.end());
}

inline std::optional<std::string> getenvUtf8(const char* name) {
#if defined(_WIN32)
    const std::wstring wname(name, name + std::strlen(name));
    const wchar_t* v = _wgetenv(wname.c_str());
    if (!v) return std::nullopt;
    return utf8FromPath(std::filesystem::path(v));
#else
    const char* v = std::getenv(name);
    if (!v) return std::nullopt;
    return std::string(v);
#endif
}

} // namespace oscad
