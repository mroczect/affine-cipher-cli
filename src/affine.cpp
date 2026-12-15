#include "affine.hpp"
#include "mod.hpp"

namespace affine {
namespace {

constexpr bool isAlpha(char c) noexcept {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

constexpr int toUpperIndex(char c) noexcept {
    return (c >= 'a' && c <= 'z') ? (c - 'a') : (c - 'A');
}

char transform(char c, int a, int b) noexcept {
    if (!isAlpha(c)) return c;
    const int p = toUpperIndex(c);
    const int out = mod::positive(a * p + b, ALPHABET);
    return static_cast<char>('A' + out);
}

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
