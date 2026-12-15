#include "cli.hpp"
#include "affine.hpp"
#include "mod.hpp"

#include <charconv>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

/**
 * Implementation of the CLI driver.
 *
 * Structure:
 *   - Mode    — enum of the supported subcommands (+ help)
 *   - Command — parsed valid command with all arguments
 *   - Error   — parse failure with message and usage flag
 *   - parse() — argv → variant<Command, Error>, no exceptions
 *   - handle* — command execution, returns exit code
 *   - run()   — top-level dispatch
 *
 * No exceptions are thrown anywhere. Parse failures are represented as
 * Error in the variant; handlers report errors to stderr and return an
 * exit code.
 */
namespace cli {
namespace {

/**
 * Mode — the subcommands supported by cipher_tool.
 */
enum class Mode { Encrypt, Decrypt, Validate, Help };

/**
 * Command — a successfully parsed subcommand with all arguments.
 *
 * For Mode::Validate, only `a` is meaningful; `text` and `b` are present
 * for struct uniformity but unused. For Mode::Help, all payload fields
 * are ignored.
 */
struct Command {
    Mode mode;
    std::string text;   // cipher input (empty for Validate / Help)
    int a;              // key component 'a' (or the argument for Validate)
    int b;              // key component 'b' (unused for Validate / Help)
};

/**
 * Error — a parse failure.
 *
 * `message` is a human-readable description. `usage` is true if the error
 * should be followed by the usage synopsis on stderr (as distinct from
 * runtime errors like invalid key, which do not need usage).
 */
struct Error {
    std::string message;
    bool usage;
};

/**
 * parseInt — parse a string_view as base-10 int, no exceptions.
 *
 * Uses std::from_chars (C++17): locale-independent, no allocation.
 * Returns std::nullopt on any of:
 *   - empty input
 *   - non-digit characters
 *   - trailing garbage
 *   - overflow
 *
 * Rejects leading '+' or whitespace; only pure integer strings accepted.
 * Negative numbers accepted (from_chars parses the sign).
 */
std::optional<int> parseInt(std::string_view s) noexcept {
    if (s.empty()) return std::nullopt;
    int value = 0;
    const auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), value);
    if (ec != std::errc{} || ptr != s.data() + s.size()) return std::nullopt;
    return value;
}

/**
 * printUsage — emit usage synopsis to a stream.
 *
 * Uses argv[0] as the program name so the synopsis matches how the user
 * invoked the tool. Takes an ostream reference so callers can direct
 * usage to stdout (--help) or stderr (errors).
 */
void printUsage(std::ostream& os, std::string_view prog) {
    os << "Usage:\n"
       << "  " << prog << " validate <a>\n"
       << "  " << prog << " encrypt <text> <a> <b>\n"
       << "  " << prog << " decrypt <text> <a> <b>\n";
}

/**
 * parse — parse argv into a Command or Error.
 *
 * Grammar:
 *   cipher_tool -h | --help
 *   cipher_tool validate <a>
 *   cipher_tool encrypt  <text> <a> <b>
 *   cipher_tool decrypt  <text> <a> <b>
 *
 * Any deviation (wrong arg count, non-integer where integer expected,
 * unknown subcommand) returns Error{message, usage=true}. There is no
 * partial-parse outcome.
 *
 * Returns variant<Command, Error>; callers use std::get_if to inspect.
 * The variant is guaranteed to hold exactly one of the two alternatives.
 */
std::variant<Command, Error> parse(int argc, char** argv) {
    if (argc < 2) {
        return Error{ "no command given", true };
    }

    const std::string_view mode = argv[1];

    // [FIX] Recognize -h / --help as a valid subcommand that prints usage
    // and exits successfully (exit code 0).
    if (mode == "-h" || mode == "--help") {
        return Command{ Mode::Help, "", 0, 0 };
    }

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

/**
 * handleValidate — execute the `validate` subcommand.
 *
 * Validates the 'a' component of an affine key:
 *   1. Normalize a into [0, 26)
 *   2. Check gcd(a, 26) == 1
 *
 * On success prints VALID plus the inverse (useful side-output — users
 * often want to know what a^-1 is). On failure prints INVALID plus the
 * actual gcd and a hint explaining the requirement.
 *
 * Returns:
 *   0  key is valid
 *   2  key is invalid (gcd(a, 26) != 1)
 *
 * Output format:
 *   Line 1: "VALID" or "INVALID"
 *   Lines 2+: indented "key : value" pairs — stable for tests
 */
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

/**
 * handleCipher — execute the `encrypt` or `decrypt` subcommand.
 *
 * Validates the key via makeKey(). If invalid (gcd(a, 26) != 1), prints
 * an error to stderr and returns exit code 2. Deliberately distinct from
 * generic argument errors (1) so scripts can distinguish "bad key" from
 * "bad command".
 *
 * For decrypt, also prints the inverse — useful for auditing that decrypt
 * is consistent with the key.
 *
 * Returns:
 *   0  operation succeeded
 *   2  key invalid (no inverse exists)
 */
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
        case Mode::Help:
            // Print to stdout and exit successfully — standard CLI
            // convention, and what tests/run_tests.sh expects.
            printUsage(std::cout, prog);
            return 0;
        case Mode::Validate: return handleValidate(cmd.a);
        case Mode::Encrypt:  return handleCipher(Mode::Encrypt, cmd.text, cmd.a, cmd.b);
        case Mode::Decrypt:  return handleCipher(Mode::Decrypt, cmd.text, cmd.a, cmd.b);
    }
    return 1;
}

} // namespace cli
