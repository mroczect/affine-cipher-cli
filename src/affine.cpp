#include "affine.hpp"
#include "mod.hpp"

/**
 * Implementation of the affine cipher.
 *
 * Case handling: input characters (upper or lower) are folded to indices
 * 0..25 by toUpperIndex(); output is always uppercase. Non-alpha characters
 * pass through unchanged so that "ORD42", "INV-2026-11-17-42", and similar
 * structured tokens survive encryption intact.
 */
namespace affine {
namespace {

/**
 * isAlpha — true iff c is an ASCII letter (A-Z or a-z).
 *
 * Explicit range comparison rather than std::isalpha, which would require
 * a locale and an unsigned char cast at every call site.
 */
constexpr bool isAlpha(char c) noexcept {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

/**
 * toUpperIndex — map a letter to its alphabet index, A=0..Z=25.
 *
 * Case-insensitive: 'A' and 'a' both map to 0, 'B'/'b' to 1, etc.
 * Caller must ensure isAlpha(c) is true.
 */
constexpr int toUpperIndex(char c) noexcept {
    return (c >= 'a' && c <= 'z') ? (c - 'a') : (c - 'A');
}

/**
 * transform — apply the encryption formula to one character.
 *
 * Non-alpha characters are returned unchanged. Alpha characters are
 * converted to index, transformed, and converted back to uppercase.
 *
 * Cost: O(1).
 */
char transform(char c, int a, int b) noexcept {
    if (!isAlpha(c)) return c;
    const int p = toUpperIndex(c);
    const int out = mod::positive(a * p + b, ALPHABET);
    return static_cast<char>('A' + out);
}

/**
 * inverseTransform — apply the decryption formula to one character.
 *
 * Mirror of transform(): p = aInv * (c - b) mod 26. Non-alpha unchanged.
 * Output always uppercase.
 *
 * Cost: O(1).
 */
char inverseTransform(char c, int aInv, int b) noexcept {
    if (!isAlpha(c)) return c;
    const int cv = toUpperIndex(c);
    const int p = mod::positive(aInv * (cv - b), ALPHABET);
    return static_cast<char>('A' + p);
}

} // namespace

std::optional<Key> makeKey(int a, int b) noexcept {
    const int aNorm = mod::positive(a, ALPHABET);
    const int bNorm = mod::positive(b, ALPHABET);
    const auto aInv = mod::inverse(aNorm, ALPHABET);
    if (!aInv) return std::nullopt;
    return Key{ aNorm, bNorm, *aInv };
}

std::string encrypt(std::string_view plain, const Key& key) {
    std::string out;
    out.reserve(plain.size());
    for (char c : plain) out.push_back(transform(c, key.a, key.b));
    return out;
}

std::string decrypt(std::string_view cipher, const Key& key) {
    std::string out;
    out.reserve(cipher.size());
    for (char c : cipher) out.push_back(inverseTransform(c, key.aInv, key.b));
    return out;
}

} // namespace affine
