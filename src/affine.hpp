#pragma once

#include <optional>
#include <string>
#include <string_view>

/**
 * affine — Affine cipher over the 26-letter Latin alphabet.
 *
 * Monoalphabetic substitution defined by:
 *
 *     E(x) = (a * x + b) mod 26
 *     D(y) = a^-1 * (y - b) mod 26
 *
 * where x, y are letter indices (A=0, B=1, ..., Z=25) and `a` must be
 * coprime to 26 for the cipher to be invertible.
 *
 * Non-alphabetic characters (digits, punctuation, whitespace) are copied
 * verbatim, so structured text like "ORD42" or "INV-2026-11-17-42"
 * survives encryption with delimiters intact.
 *
 * Output is always UPPERCASE. Input may be mixed case; case is folded on
 * the way in.
 */
namespace affine {

/**
 * ALPHABET — size of the cipher alphabet (A-Z).
 *
 * Compile-time constant so the compiler can fold expressions like
 * `a * x + b` against it. All modulo operations in this module are
 * relative to ALPHABET.
 */
constexpr int ALPHABET = 26;

/**
 * Key — validated affine cipher key with cached inverse.
 *
 * Invariants (enforced by makeKey):
 *   - 0 <= a < 26
 *   - 0 <= b < 26
 *   - 0 <= aInv < 26
 *   - (a * aInv) mod 26 == 1
 *
 * The struct cannot be constructed directly; the only way to obtain a Key
 * is through makeKey(), which validates and returns std::nullopt on
 * failure. This is a "parse, don't validate" pattern: the invariant is
 * enforced at the boundary, not re-checked at every use.
 *
 * Storing aInv avoids re-running extended Euclid on every encrypt/decrypt
 * call. For decrypt, the caller supplies the key; the cached aInv is used
 * directly.
 */
struct Key {
    int a;      // multiplicative component, in [0, 26), coprime to 26
    int b;      // additive component (shift), in [0, 26)
    int aInv;   // modular inverse of a mod 26, in [0, 26)
};

/**
 * makeKey — construct and validate a Key.
 *
 * Normalizes a and b into [0, 26), then computes the modular inverse of a.
 * Returns std::nullopt if gcd(a, 26) != 1 (no inverse exists, cipher not
 * invertible).
 *
 * Cost: O(log 26) — effectively constant.
 *
 * Examples:
 *   makeKey(15, 4)   → Key{15, 4, 7}   (15 * 7 mod 26 = 1)
 *   makeKey(7, 3)    → Key{7, 3, 15}
 *   makeKey(6, 5)    → nullopt         (gcd(6, 26) = 2)
 *   makeKey(13, 0)   → nullopt         (gcd(13, 26) = 13)
 *   makeKey(-11, 30) → Key{15, 4, 7}   (normalized into range)
 */
[[nodiscard]] std::optional<Key> makeKey(int a, int b) noexcept;

/**
 * encrypt — transform plaintext to ciphertext.
 *
 * Maps each letter via c = (a * p + b) mod 26. Non-alpha characters
 * copied verbatim. Lowercase input folded to uppercase; output always
 * uppercase.
 *
 * Cost: O(n) in input length.
 *
 * Example:
 *   encrypt("VIRUS", Key{15, 4, 7}) == "HUZSO"
 *   encrypt("ORD42", Key{15, 4, 7}) == "GZX42"  (digits unchanged)
 */
[[nodiscard]] std::string encrypt(std::string_view plain, const Key& key);

/**
 * decrypt — inverse-transform ciphertext to plaintext.
 *
 * Maps each letter via p = aInv * (c - b) mod 26. Uses the cached aInv
 * from the key. Non-alpha characters copied verbatim. Output always
 * uppercase.
 *
 * Cost: O(n) in input length.
 *
 * Example:
 *   decrypt("HUZSO", Key{15, 4, 7}) == "VIRUS"
 *   decrypt("GZX42", Key{15, 4, 7}) == "ORD42"
 */
[[nodiscard]] std::string decrypt(std::string_view cipher, const Key& key);

} // namespace affine
