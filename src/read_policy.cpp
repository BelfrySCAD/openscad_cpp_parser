#include "openscad_cpp_parser/api.hpp"
#include "openscad_cpp_parser/utf8_path.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;

namespace oscad {

namespace {

// Compared as generic ('/'-separated) strings, lower-cased where the file
// system ignores case, so /ETC/passwd and C:\Windows\... match too.
std::string comparable(const fs::path& p) {
    std::string s = utf8GenericFromPath(p);
#if defined(_WIN32) || defined(__APPLE__)
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
#endif
    while (s.size() > 1 && s.back() == '/') s.pop_back();
    return s;
}

// The places a script has no business reading: system configuration and
// devices, credentials and keys, browser profiles, and BelfrySCAD's own
// settings and logs (the settings hold its MCP bridge token). Real paths, so
// /etc becomes /private/etc on macOS, as a file under it resolves.
std::vector<std::string> protectedPlaces() {
    std::vector<fs::path> places;
#if defined(_WIN32)
    const std::string root = getenvUtf8("SystemRoot").value_or("C:\\Windows");
    places.push_back(pathFromUtf8(root) / "System32" / "config");
    const auto home = getenvUtf8("USERPROFILE");
    if (const auto local = getenvUtf8("LOCALAPPDATA")) {
        const fs::path l = pathFromUtf8(*local);
        for (const char* d : {"Google/Chrome/User Data", "Microsoft/Edge/User Data", "BraveSoftware",
                              "BelfrySCAD/logs"})
            places.push_back(l / pathFromUtf8(d));
    }
    if (const auto roaming = getenvUtf8("APPDATA")) {
        const fs::path r = pathFromUtf8(*roaming);
        for (const char* d : {"Mozilla", "Microsoft/Credentials", "Microsoft/Protect", "gcloud"})
            places.push_back(r / pathFromUtf8(d));
    }
#else
    for (const char* d : {"/etc", "/proc", "/sys", "/dev", "/boot", "/root", "/var/db", "/var/root",
                          "/Library/Keychains", "/System/Library/Keychains"})
        places.push_back(d);
    const auto home = getenvUtf8("HOME");
#endif
    if (home && !home->empty()) {
        const fs::path h = pathFromUtf8(*home);
        for (const char* d : {
                 // Keys and credentials.
                 ".ssh", ".gnupg", ".aws", ".netrc", ".kube", ".docker", ".config/gcloud",
                 // Tools and model stores (user decision, 2026-12-19).
                 ".homebrew", ".npm", ".platformio", ".ollama", ".lmstudio", ".hermes",
                 // macOS: keychains, browser profiles, BelfrySCAD's settings and logs.
                 "Library/Keychains", "Library/Cookies", "Library/Safari",
                 "Library/Application Support/Google/Chrome", "Library/Application Support/Firefox",
                 "Library/Application Support/BraveSoftware", "Library/Application Support/Microsoft Edge",
                 "Library/Preferences/com.belfryscad.BelfrySCAD.plist",
                 "Library/Application Support/BelfrySCAD/logs",
                 // Linux: browser profiles, BelfrySCAD's settings and logs.
                 ".mozilla", ".config/google-chrome", ".config/chromium", ".config/BraveSoftware",
                 ".config/microsoft-edge", ".config/BelfrySCAD", ".local/share/BelfrySCAD/logs"})
            places.push_back(h / pathFromUtf8(d));
    }
    const auto real = [](const fs::path& p) {
        std::error_code ec;
        const fs::path r = fs::weakly_canonical(p, ec);
        return comparable(ec ? p : r);
    };
    // /root, or macOS's /var/root, as someone's own home: only the private
    // corners listed above are off limits, as for any other home.
    const std::string ownHome = home && !home->empty() ? real(pathFromUtf8(*home)) : "";
    std::vector<std::string> out;
    for (const fs::path& p : places) {
        std::string r = real(p);
        if (r != ownHome) out.push_back(std::move(r));
    }
    return out;
}

} // namespace

std::string scriptReadRefusal(const std::string& path) {
    std::error_code ec;
    const fs::path real = fs::canonical(pathFromUtf8(path), ec);
    if (ec) return "";   // missing: the read itself reports that
    // A device, FIFO or socket can hang the read or stream forever; a
    // directory just fails to read, which each reader already reports.
    if (!fs::is_regular_file(real, ec) && !fs::is_directory(real, ec)) return "it is not a regular file";
    const std::string file = comparable(real);
    for (const std::string& place : protectedPlaces()) {
        if (file.size() >= place.size() && file.compare(0, place.size(), place) == 0 &&
            (file.size() == place.size() || file[place.size()] == '/'))
            return "it is in a protected location (" + place + ")";
    }
    return "";
}

} // namespace oscad
