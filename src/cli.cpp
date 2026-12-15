#include "cli.hpp"
#include "affine.hpp"
#include "mod.hpp"

#include <charconv>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

namespace cli {
namespace {

enum class Mode { Encrypt, Decrypt, Validate };

struct Command {
    Mode mode;
    std::string text;
    int a;
    int b;
};

struct Error {
    std::string message;
    bool usage;
};

std::optional<int> parseInt(std::string_view s) noexcept {
    if (s.empty()) return std::nullopt;
    int value = 0;
    const auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), value);
    if (ec != std::errc{} || ptr != s.data() + s.size()) return std::nullopt;
    return value;
}

void printUsage(std::ostream& os, std::string_view prog) {
    os << "Usage:\n"
       << "  " << prog << " validate <a>\n"
       << "  " << prog << " encrypt <text> <a> <b>\n"
       << "  " << prog << " decrypt <text> <a> <b>\n";
}

std::variant<Command, Error> parse(int argc, char** argv) {
    if (argc < 2) {
        return Error{ "no command given", true };
    }

    const std::string_view mode = argv[1];

    if (mode == "validate") {
        if (argc != 3) return Error{ "validate takes exactly 1 argument", true };
        const auto a = parseInt(argv[2]);
        if (!a) return Error{ "invalid integer for <a>", true };
        return Command{ Mode::Validate, "", *a, 0 };
    }

    if (mode == "encrypt" || mode == "decrypt") {
        if (argc != 5) return Error{ "needs exactly 3 arguments: <text> <a> <b>", true };
        const auto a = parseInt(argv[3]);
        const auto b = parseInt(argv[4]);
        if (!a || !b) return Error{ "invalid integer for key (a or b)", true };
        return Command{
            mode == "encrypt" ? Mode::Encrypt : Mode::Decrypt,
            argv[2],
            *a,
            *b
        };
    }

    return Error{ "unknown command: " + std::string(mode), true };
}

int handleValidate(int rawA) {
    const int a = mod::positive(rawA, affine::ALPHABET);

    if (!mod::isCoprime(a, affine::ALPHABET)) {
        std::cout << "INVALID\n"
                  << "  a          : " << a << "\n"
                  << "  gcd(a,26)  : " << mod::gcd(a, affine::ALPHABET) << "\n"
                  << "  alasan     : a harus relatif prima terhadap 26\n";
        return 2;
    }

    const auto inv = mod::inverse(a, affine::ALPHABET);
    const int invVal = inv ? *inv : 0;

    std::cout << "VALID\n"
              << "  a          : " << a << "\n"
              << "  gcd(a,26)  : 1\n"
              << "  invers a   : " << invVal << "\n"
              << "  cek        : " << a << " * " << invVal
              << " mod 26 = " << mod::positive(a * invVal, affine::ALPHABET) << "\n";
    return 0;
}

int handleCipher(Mode mode, std::string_view text, int rawA, int rawB) {
    const auto key = affine::makeKey(rawA, rawB);

    if (!key) {
        const int a = mod::positive(rawA, affine::ALPHABET);
        std::cerr << "ERROR: kunci a=" << a
                  << " tidak valid (gcd(a,26)="
                  << mod::gcd(a, affine::ALPHABET) << ")\n";
        return 2;
    }

    if (mode == Mode::Encrypt) {
        std::cout << "ENCRYPT\n"
                  << "  input      : " << text << "\n"
                  << "  kunci      : a=" << key->a << ", b=" << key->b << "\n"
                  << "  hasil      : " << affine::encrypt(text, *key) << "\n";
        return 0;
    }

    std::cout << "DECRYPT\n"
              << "  input      : " << text << "\n"
              << "  kunci      : a=" << key->a << ", b=" << key->b << "\n"
              << "  invers a   : " << key->aInv << "\n"
              << "  hasil      : " << affine::decrypt(text, *key) << "\n";
    return 0;
}

} // namespace

int run(int argc, char** argv) {
    const std::string_view prog = (argc > 0) ? argv[0] : "cipher_tool";

    const auto parsed = parse(argc, argv);

    if (const auto* err = std::get_if<Error>(&parsed)) {
        std::cerr << "ERROR: " << err->message << "\n";
        if (err->usage) {
            std::cerr << "\n";
            printUsage(std::cerr, prog);
        }
        return 1;
    }

    const auto& cmd = std::get<Command>(parsed);
    switch (cmd.mode) {
        case Mode::Validate: return handleValidate(cmd.a);
        case Mode::Encrypt:  return handleCipher(Mode::Encrypt, cmd.text, cmd.a, cmd.b);
        case Mode::Decrypt:  return handleCipher(Mode::Decrypt, cmd.text, cmd.a, cmd.b);
    }
    return 1;
}

} // namespace cli
