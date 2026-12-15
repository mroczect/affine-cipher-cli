#pragma once

#include <optional>

namespace mod {

[[nodiscard]] constexpr int positive(int a, int m) noexcept {
    const int r = a % m;
    return r < 0 ? r + m : r;
}

[[nodiscard]] constexpr int gcd(int a, int b) noexcept {
    if (a < 0) a = -a;
    if (b < 0) b = -b;
    while (b != 0) {
        const int t = a % b;
        a = b;
        b = t;
    }
    return a;
}

[[nodiscard]] constexpr bool isCoprime(int a, int m) noexcept {
    return gcd(a, m) == 1;
}

[[nodiscard]] std::optional<int> inverse(int a, int m) noexcept;

} // namespace mod
