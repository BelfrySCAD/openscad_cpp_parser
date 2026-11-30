#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <ostream>
#include <string>
#include <string_view>

namespace oscad {

// An immutable string whose copies share one buffer: copying is a reference
// count bump, never a copy of the characters. For a value copied far more
// often than it is built -- a file name stamped on every AST node of that
// file, a string Value passed through function calls -- where std::string
// would copy the characters at every step once they outgrow its inline
// buffer (22 bytes in libc++, 15 in libstdc++ and MSVC).
//
// Reads as a `const std::string&`, so code that only reads a string takes
// one unchanged. The empty string holds no buffer at all.
class SharedString {
public:
    SharedString() = default;
    SharedString(std::string s) // NOLINT(google-explicit-constructor): a drop-in for std::string
        : p_(s.empty() ? nullptr : std::make_shared<const std::string>(std::move(s))) {}
    SharedString(const char* s) : SharedString(std::string(s)) {} // NOLINT(google-explicit-constructor)
    SharedString(std::string_view s) : SharedString(std::string(s)) {} // NOLINT(google-explicit-constructor)

    const std::string& str() const { return p_ ? *p_ : empty_(); }
    operator const std::string&() const { return str(); } // NOLINT(google-explicit-constructor)
    operator std::string_view() const { return str(); }   // NOLINT(google-explicit-constructor)

    size_t size() const { return str().size(); }
    size_t length() const { return str().size(); }
    bool empty() const { return !p_; }
    const char* c_str() const { return str().c_str(); }
    const char* data() const { return str().data(); }
    std::string::const_iterator begin() const { return str().begin(); }
    std::string::const_iterator end() const { return str().end(); }
    char operator[](size_t i) const { return str()[i]; }

    friend bool operator==(const SharedString& a, const SharedString& b) {
        return a.p_ == b.p_ || a.str() == b.str();
    }
    friend bool operator!=(const SharedString& a, const SharedString& b) { return !(a == b); }
    friend bool operator<(const SharedString& a, const SharedString& b) { return a.str() < b.str(); }
    friend bool operator==(const SharedString& a, const std::string& b) { return a.str() == b; }
    friend bool operator==(const std::string& a, const SharedString& b) { return a == b.str(); }
    friend bool operator!=(const SharedString& a, const std::string& b) { return a.str() != b; }
    friend bool operator!=(const std::string& a, const SharedString& b) { return a != b.str(); }
    friend bool operator==(const SharedString& a, const char* b) { return a.str() == b; }
    friend bool operator!=(const SharedString& a, const char* b) { return a.str() != b; }
    friend std::string operator+(const std::string& a, const SharedString& b) { return a + b.str(); }
    friend std::string operator+(const SharedString& a, const std::string& b) { return a.str() + b; }
    friend std::string operator+(const char* a, const SharedString& b) { return a + b.str(); }
    friend std::string operator+(const SharedString& a, const char* b) { return a.str() + b; }
    friend std::ostream& operator<<(std::ostream& os, const SharedString& s) { return os << s.str(); }

private:
    static const std::string& empty_() {
        static const std::string e;
        return e;
    }
    std::shared_ptr<const std::string> p_;
};

} // namespace oscad

template <> struct std::hash<oscad::SharedString> {
    size_t operator()(const oscad::SharedString& s) const noexcept { return std::hash<std::string>{}(s.str()); }
};
