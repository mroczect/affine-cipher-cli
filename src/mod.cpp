#include "mod.hpp"

namespace mod {
namespace {

struct Bezout {
    int g;
    int x;
    int y;
};

constexpr Bezout extendedEuclid(int a, int b) noexcept {
    if (b == 0) return { a, 1, 0 };
    const Bezout inner = extendedEuclid(b, a % b);
    return { inner.g, inner.y, inner.x - (a / b) * inner.y };
}

} // namespace

std::optional<int> inverse(int a, int m) noexcept {
    if (m <= 0) return std::nullopt;
    const int aNorm = positive(a, m);
    const Bezout bez = extendedEuclid(aNorm, m);
    if (bez.g != 1) return std::nullopt;
    return positive(bez.x, m);
}

} // namespace mod
