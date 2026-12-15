#pragma once

#include <charconv>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <string>
#include <string_view>

namespace galonku {

/**
 * trim — remove leading and trailing ASCII whitespace.
 */
inline std::string trim(std::string_view sv) {
    size_t s = 0, e = sv.size();
    while (s < e && std::isspace(static_cast<unsigned char>(sv[s]))) ++s;
    while (e > s && std::isspace(static_cast<unsigned char>(sv[e - 1]))) --e;
    return std::string(sv.substr(s, e - s));
}

/**
 * parseOrderID — strict base-10 integer parser.
 *
 * Unlike std::stoi, this rejects:
 *   - trailing characters ("42x")
 *   - leading whitespace
 *   - overflow
 *
 * Returns true and sets `out` on success, false otherwise.
 */
inline bool parseOrderID(std::string_view s, int& out) noexcept {
    if (s.empty()) return false;
    int value = 0;
    const auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), value);
    if (ec != std::errc{} || ptr != s.data() + s.size()) return false;
    out = value;
    return true;
}

/**
 * emit — print one aligned log line to stdout.
 *
 * Format: <role> <key> <value>\n with fixed column widths (8 + 10).
 */
inline void emit(std::string_view role, std::string_view key, std::string_view val) {
    std::cout << std::left
              << std::setw(8)  << role
              << std::setw(10) << key
              << val
              << "\n";
}

} // namespace galonku
