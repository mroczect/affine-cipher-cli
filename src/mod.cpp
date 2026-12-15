#include "mod.hpp"

/**
 * Implementation of mod::inverse().
 *
 * Extended Euclidean algorithm is recursive for clarity. Input values fit
 * comfortably in int and the recursion depth is O(log min(a, m)) — well
 * under any stack limit.
 *
 * The Bezout triple (g, x, y) satisfies the invariant:
 *     a * x + b * y == g
 * where g is the gcd of the original (a, b) pair.
 */
namespace mod {
namespace {

/**
 * Bezout — result of the extended Euclidean algorithm.
 *
 * Fields:
 *   g — gcd of the original inputs
 *   x — coefficient for the original 'a'
 *   y — coefficient for the original 'b'
 */
struct Bezout {
    int g;
    int x;
    int y;
};

/**
 * extendedEuclid — recursive extended Euclidean algorithm.
 *
 * Given a, b >= 0, returns (g, x, y) such that:
 *     g = gcd(a, b)
 *     g = a * x + b * y
 *
 * Base case: b == 0. Then g = a, x = 1, y = 0.
 *   Check: a*1 + 0*0 = a = g. Correct.
 *
 * Inductive step: recurse on (b, a % b) → (g, x', y').
 *   g = b * x' + (a % b) * y'
 *     = b * x' + (a - (a/b)*b) * y'
 *     = a * y' + b * (x' - (a/b) * y')
 *   So the coefficients are (y', x' - (a/b)*y').
 *
 * Both inputs are assumed non-negative. mod::inverse() normalizes to
 * positive values before calling this.
 */
constexpr Bezout extendedEuclid(int a, int b) noexcept {
    if (b == 0) return { a, 1, 0 };
    const Bezout inner = extendedEuclid(b, a % b);
    return { inner.g, inner.y, inner.x - (a / b) * inner.y };
}

} // namespace

std::optional<int> inverse(int a, int m) noexcept {
    if (m <= 0) return std::nullopt;

    // Normalize 'a' into [0, m) so the Bezout coefficient corresponds to
    // the canonical representative. The inverse is invariant under
    // shifting a by multiples of m.
    const int aNorm = positive(a, m);

    const Bezout bez = extendedEuclid(aNorm, m);

    // Inverse exists iff gcd(a, m) == 1.
    if (bez.g != 1) return std::nullopt;

    // bez.x may be negative; normalize into [0, m).
    return positive(bez.x, m);
}

} // namespace mod
