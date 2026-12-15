#pragma once

#include <optional>

/**
 * mod — modular arithmetic primitives.
 *
 * Provides the integer operations that underpin the affine cipher:
 * Euclidean remainder, greatest common divisor, coprimality test, and
 * modular multiplicative inverse.
 *
 * All operations are pure (no side effects, no global state) and marked
 * noexcept. Functions that can fail (`inverse`) return std::optional;
 * there is no exception path.
 */
namespace mod {

/**
 * positive — Euclidean remainder, always non-negative.
 *
 * Computes `a mod m` with the result in [0, m). The C++ `%` operator
 * returns a negative remainder for negative dividends (`-5 % 3 == -2`);
 * this function returns the mathematically correct non-negative result
 * (`positive(-5, 3) == 1`).
 *
 * Precondition: m > 0. Behavior is undefined if m <= 0.
 * Cost: O(1).
 */
[[nodiscard]] constexpr int positive(int a, int m) noexcept {
    const int r = a % m;
    return r < 0 ? r + m : r;
}

/**
 * gcd — greatest common divisor, non-negative.
 *
 * Iterative Euclidean algorithm. Negative inputs are handled by taking
 * absolute values. Returns the largest positive integer dividing both.
 *
 * Edge cases:
 *   gcd(0, 0) = 0
 *   gcd(0, n) = |n|
 *   gcd(n, 0) = |n|
 *
 * Cost: O(log min(|a|, |b|)).
 */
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

/**
 * isCoprime — true iff gcd(a, m) == 1.
 *
 * Used to validate affine cipher keys: a key component `a` is valid iff
 * it is coprime to the alphabet size (26).
 *
 * Cost: O(log min(|a|, |m|)).
 */
[[nodiscard]] constexpr bool isCoprime(int a, int m) noexcept {
    return gcd(a, m) == 1;
}

/**
 * inverse — modular multiplicative inverse of a modulo m.
 *
 * Returns the unique x in [0, m) such that `(a * x) mod m == 1`.
 * Returns std::nullopt if no such x exists (gcd(a, m) != 1) or if m <= 0.
 *
 * Implementation uses the extended Euclidean algorithm to find Bezout
 * coefficients x, y with `a * x + m * y = gcd(a, m)`. When gcd == 1,
 * x is the desired inverse.
 *
 * Cost: O(log min(a, m)).
 *
 * Examples:
 *   inverse(7, 26)  == 15       (7 * 15 = 105 = 4*26 + 1)
 *   inverse(15, 26) == 7
 *   inverse(6, 26)  == nullopt  (gcd(6, 26) = 2)
 *   inverse(0, 26)  == nullopt  (gcd(0, 26) = 26)
 */
[[nodiscard]] std::optional<int> inverse(int a, int m) noexcept;

} // namespace mod
