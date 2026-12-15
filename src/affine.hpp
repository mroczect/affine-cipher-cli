#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace affine {

constexpr int ALPHABET = 26;

struct Key {
    int a;
    int b;
    int aInv;
};

[[nodiscard]] std::optional<Key> makeKey(int a, int b) noexcept;

[[nodiscard]] std::string encrypt(std::string_view plain, const Key& key);
[[nodiscard]] std::string decrypt(std::string_view cipher, const Key& key);

} // namespace affine
