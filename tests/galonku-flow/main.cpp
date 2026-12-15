/**
 * galonku_flow.cpp
 *
 * GalonKu invoice token verification — end-to-end simulation.
 *
 * ============================================================================
 * OVERVIEW
 * ============================================================================
 *
 * Standalone C++ executable that simulates the invoice verification flow of
 * the GalonKu PHP + MySQL application (project PBL). It drives the real
 * `cipher_tool` binary from the parent repository via popen() rather than
 * mocking the cipher operations, so the flow exercises the actual encrypt
 * and decrypt code paths.
 *
 * The program mirrors two PHP endpoints:
 *
 *   1. Agent invoice generation  (agent/invoice.php)
 *        - Reads order data from the database
 *        - Encrypts "ORD<id>" with the Affine cipher (key a=15, b=4)
 *        - Prints the resulting token on the invoice
 *
 *   2. Admin token verification  (admin/verifikasi_token.php)
 *        - Receives a token from the admin
 *        - Decrypts it with the same key
 *        - Extracts the order id from the "ORD<id>" plaintext
 *        - Looks up the order in the database
 *        - Reports VALID or INVALID with a reason
 *
 * ============================================================================
 * DATA SOURCES
 * ============================================================================
 *
 * orders.txt
 *     Simulated `orders` table. CSV format, one order per line:
 *
 *         id,customer,total,date
 *
 *     Lines starting with '#' and empty lines are ignored. Malformed rows
 *     are silently skipped. Example:
 *
 *         42,Wijaya Depot,19000,2026-11-17
 *
 * <repo>/build/cipher_tool
 *     Real cipher executable from the parent repository. Invoked via shell
 *     for encrypt/decrypt operations. See `src/cli.cpp` in the parent repo
 *     for the exact CLI contract.
 *
 * ============================================================================
 * CLI CONTRACT — cipher_tool
 * ============================================================================
 *
 * The parent binary emits human-readable output. Relevant lines:
 *
 *     $ cipher_tool encrypt <text> <a> <b>
 *     ENCRYPT
 *       input      : <text>
 *       kunci      : a=<a>, b=<b>
 *       hasil      : <ciphertext>
 *
 *     $ cipher_tool decrypt <text> <a> <b>
 *     DECRYPT
 *       input      : <text>
 *       kunci      : a=<a>, b=<b>
 *       invers a   : <a^-1 mod 26>
 *       hasil      : <plaintext>
 *
 *     $ cipher_tool validate <a>
 *     VALID | INVALID
 *       ...
 *
 * This program parses the "hasil      :" line to extract the cipher output.
 *
 * ============================================================================
 * EXIT CODES
 * ============================================================================
 *
 *   0   Success. Verification completed and the result is VALID.
 *   1   Fatal error. Bad arguments, missing files, no orders loaded,
 *       or order id not found during agent flow.
 *   2   Cipher operation failed during the agent flow. cipher_tool
 *       returned a non-zero exit code or its output could not be parsed.
 *   3   Admin verification returned INVALID. The token was rejected with
 *       a reason printed on stderr.
 *
 * ============================================================================
 * INTERNAL STRUCTURE
 * ============================================================================
 *
 *   Order            Data row from orders.txt
 *   PipeResult       Captured stdout + exit code from a shell command
 *
 *   trim()           Strip leading/trailing whitespace from a string_view
 *   emit()           Print one aligned `role  key  value` line
 *   run_pipe()       Execute a command, capture stdout, wait for exit
 *   extract_hasil()  Parse the "hasil :" line from cipher_tool output
 *   load_orders()    Read orders.txt into vector<Order>
 *   find_order()     Linear search by id
 *   admin_verify()   Decrypt a token, parse, look up, report result
 *   full_flow()      Agent invoice generation + admin verification
 *   usage()          Print CLI usage to stderr
 *   main()           Path resolution, argument parsing, dispatch
 *
 * ============================================================================
 * DEPENDENCIES
 * ============================================================================
 *
 *   - C++20 (std::filesystem, std::optional, std::string_view)
 *   - POSIX popen() / pclose() — Linux and macOS only, not Windows
 *   - Local files: orders.txt, <repo>/build/cipher_tool
 *   - Build: g++ -std=c++20 -Wall -Wextra -Wpedantic -Werror -O2
 *
 * ============================================================================
 * NOT SIMULATED
 * ============================================================================
 *
 *   - PHP files themselves are not executed (agent/invoice.php,
 *     admin/verifikasi_token.php are documented for reference only)
 *   - MySQL is not queried; orders.txt stands in for the database
 *   - Authentication, session, and login state are not modeled
 *
 * ============================================================================
 * USAGE
 * ============================================================================
 *
 *   $ ./galonku_flow <id_order>          # full flow (agent + admin)
 *   $ ./galonku_flow --verify <token>    # admin verification only
 *
 * Examples:
 *
 *   $ ./galonku_flow 42
 *   $ ./galonku_flow --verify GZX42
 *   $ ./galonku_flow --verify HZX42      # tampered token — INVALID
 */

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <sys/wait.h>
#include <vector>

#ifdef _WIN32
    #include <process.h>
    // Di Windows/MinGW, pclose mengembalikan exit code langsung.
    // Macro ini meniru perilaku POSIX agar kode di bawahnya tetap sama.
    #ifndef WIFEXITED
    #define WIFEXITED(status) (((status) & 0xFF) == 0)
    #endif
    #ifndef WEXITSTATUS
    #define WEXITSTATUS(status) (((status) >> 8) & 0xFF)
    #endif
#endif

namespace {

// ---------------------------------------------------------------------------
// Data types
// ---------------------------------------------------------------------------

/**
 * Order — one row from orders.txt (stand-in for the `orders` table).
 *
 * Fields mirror the columns used by the invoice and verification flow.
 */
struct Order {
    int id = 0;                // Order id (primary key)
    std::string customer;      // Customer display name
    int total = 0;             // Total in Rupiah, integer (no decimals)
    std::string date;          // ISO date, YYYY-MM-DD
};

/**
 * PipeResult — result of a shell command executed via popen().
 *
 * `out` holds the complete stdout as a single string. `exit_code` is
 * WEXITSTATUS(3), or -1 if the child was killed or terminated abnormally.
 */
struct PipeResult {
    std::string out;
    int exit_code = -1;
};

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

/**
 * trim — remove leading and trailing ASCII whitespace.
 *
 * Returns a copy of the string_view with all leading and trailing
 * whitespace characters (space, tab, newline, carriage return) removed.
 */
std::string trim(std::string_view sv) {
    size_t s = 0, e = sv.size();
    while (s < e && std::isspace(static_cast<unsigned char>(sv[s]))) ++s;
    while (e > s && std::isspace(static_cast<unsigned char>(sv[e - 1]))) --e;
    return std::string(sv.substr(s, e - s));
}

/**
 * emit — print one aligned log line to stdout.
 *
 * Format:
 *     <role><padding><key><padding><value>\n
 *
 * Column widths: role = 8, key = 10. Left-aligned. The padding is spaces.
 * Used uniformly for all flow output to keep the log scannable.
 */
void emit(std::string_view role, std::string_view key, std::string_view val) {
    std::cout << std::left
              << std::setw(8)  << role
              << std::setw(10) << key
              << val
              << "\n";
}

/**
 * run_pipe — execute a shell command and capture its stdout.
 *
 * Runs `cmd` through the shell via popen(). Blocks until the child exits.
 * Returns a PipeResult with the full stdout and WEXITSTATUS(3). `exit_code`
 * is -1 if the child was terminated by a signal or popen() failed.
 *
 * Caller is responsible for the exit-code interpretation; this function
 * does not distinguish "command not found" (127) from "command rejected
 * input" (2) etc.
 */
PipeResult run_pipe(const std::string& cmd) {
    PipeResult res;
    FILE* p = popen(cmd.c_str(), "r");
    if (!p) return res;
    char buf[256];
    while (fgets(buf, sizeof(buf), p) != nullptr) res.out += buf;
    int st = pclose(p);
    res.exit_code = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
    return res;
}

/**
 * extract_hasil — parse the "hasil :" line from cipher_tool's stdout.
 *
 * The cipher_tool emits lines like:
 *     "  hasil      : HUZSO"
 *
 * This function finds that line (matching the exact prefix "hasil      :")
 * and returns the trimmed text after the colon. If the line is absent or
 * the output is empty, returns std::nullopt.
 *
 * Note: "hasil" is Indonesian for "result". It is the literal marker used
 * by cipher_tool's output format and is not configurable.
 */
std::optional<std::string> extract_hasil(const std::string& out) {
    std::istringstream ss(out);
    std::string line;
    while (std::getline(ss, line)) {
        auto pos = line.find("hasil      :");
        if (pos != std::string::npos) {
            return trim(line.substr(pos + 13));
        }
    }
    return std::nullopt;
}

/**
 * load_orders — read orders.txt into a vector<Order>.
 *
 * Format: one order per line, comma-separated: id,customer,total,date.
 * Lines starting with '#' are treated as comments and skipped. Blank
 * lines are skipped. Malformed rows (missing columns, non-integer id or
 * total) are silently dropped.
 *
 * Returns an empty vector if the file cannot be opened.
 */
std::vector<Order> load_orders(const std::filesystem::path& p) {
    std::vector<Order> res;
    std::ifstream in(p);
    if (!in) return res;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream ss(line);
        std::string s_id, s_total;
        Order o;
        if (std::getline(ss, s_id, ',') &&
            std::getline(ss, o.customer, ',') &&
            std::getline(ss, s_total, ',') &&
            std::getline(ss, o.date, ',')) {
            try {
                o.id = std::stoi(s_id);
                o.total = std::stoi(s_total);
                res.push_back(o);
            } catch (...) {}
        }
    }
    return res;
}

/**
 * find_order — linear search for an order by id.
 *
 * Returns the first Order whose id matches, or std::nullopt if not found.
 */
std::optional<Order> find_order(const std::vector<Order>& v, int id) {
    for (const auto& o : v) if (o.id == id) return o;
    return std::nullopt;
}

// ---------------------------------------------------------------------------
// Flow stages
// ---------------------------------------------------------------------------

/**
 * admin_verify — decrypt a token and validate it against `orders`.
 *
 * Steps:
 *   1. Run `cipher_tool decrypt <token> 15 4`
 *   2. Parse the "hasil :" line from the output
 *   3. Verify the plaintext starts with "ORD"
 *   4. Extract the numeric order id after "ORD"
 *   5. Look up that id in `orders`
 *   6. Emit a result line: VALID or INVALID with reason
 *
 * Returns:
 *   0  VALID (order matched)
 *   3  INVALID (any failure — token malformed, unknown key, order missing)
 *
 * All progress and results are written to stdout via emit(). Reason for
 * INVALID is included inline in the result line.
 */
int admin_verify(
    const std::vector<Order>& orders,
    const std::filesystem::path& tool,
    const std::string& token
) {
    emit("admin", "verify", token);

    const std::string cmd = tool.string() + " decrypt " + token + " 15 4 2>/dev/null";
    const auto r = run_pipe(cmd);

    if (r.exit_code != 0) {
        emit("admin", "result",
             "INVALID (cipher_tool exit " + std::to_string(r.exit_code) + ")");
        return 3;
    }

    const auto plain_opt = extract_hasil(r.out);
    if (!plain_opt) {
        emit("admin", "result", "INVALID (cannot parse decrypt output)");
        return 3;
    }

    const std::string& plain = *plain_opt;
    emit("admin", "decrypt", plain);

    if (plain.rfind("ORD", 0) != 0) {
        emit("admin", "result", "INVALID (prefix not ORD)");
        return 3;
    }

    const std::string id_str = plain.substr(3);
    if (id_str.empty() ||
        !std::all_of(id_str.begin(), id_str.end(),
                     [](unsigned char c) { return std::isdigit(c); })) {
        emit("admin", "result", "INVALID (malformed ID)");
        return 3;
    }

    const int id = std::stoi(id_str);
    emit("admin", "lookup", "#" + std::to_string(id));

    const auto db_opt = find_order(orders, id);
    if (!db_opt) {
        emit("admin", "result", "INVALID (order not found)");
        return 3;
    }

    emit("admin", "result", "VALID");
    emit("admin", "customer", db_opt->customer);
    emit("admin", "total", "Rp " + std::to_string(db_opt->total));
    return 0;
}

/**
 * full_flow — simulate the agent creating an invoice, then hand the
 * generated token to admin_verify().
 *
 * Steps:
 *   1. Look up the order in `orders`; abort with exit 1 if missing
 *   2. Emit the order id and generated invoice number
 *   3. Run `cipher_tool encrypt ORD<id> 15 4` to obtain a token
 *   4. Emit the token, then delegate to admin_verify()
 *
 * Returns:
 *   0  Success (admin_verify returned 0)
 *   1  Order not found
 *   2  Cipher operation failed
 *   3  Admin verification returned INVALID (propagated)
 */
int full_flow(
    const std::vector<Order>& orders,
    const std::filesystem::path& tool,
    int id_order
) {
    emit("agent", "order", "#" + std::to_string(id_order));

    const auto order_opt = find_order(orders, id_order);
    if (!order_opt) {
        emit("agent", "result", "ERROR (order not found)");
        return 1;
    }

    const Order& o = *order_opt;
    emit("agent", "invoice", "INV-" + o.date + "-" + std::to_string(o.id));

    const std::string enc_cmd =
        tool.string() + " encrypt ORD" + std::to_string(id_order) + " 15 4 2>/dev/null";
    const auto enc = run_pipe(enc_cmd);

    if (enc.exit_code != 0) {
        emit("agent", "result",
             "ERROR (cipher_tool exit " + std::to_string(enc.exit_code) + ")");
        return 2;
    }

    const auto token_opt = extract_hasil(enc.out);
    if (!token_opt) {
        emit("agent", "result", "ERROR (cannot parse encrypt output)");
        return 2;
    }

    const std::string& token = *token_opt;
    emit("agent", "token", token);

    std::cout << "\n";
    return admin_verify(orders, tool, token);
}

// ---------------------------------------------------------------------------
// CLI
// ---------------------------------------------------------------------------

/**
 * usage — print CLI usage to stderr.
 */
void usage(const char* prog) {
    std::cerr << "usage: " << prog << " <id_order>\n"
              << "       " << prog << " --verify <token>\n"
              << "\n"
              << "  <id_order>   run full flow (agent generates invoice + admin verifies)\n"
              << "  --verify     verify a token only (admin mode)\n"
              << "\n"
              << "examples:\n"
              << "  " << prog << " 42\n"
              << "  " << prog << " --verify GZX42\n"
              << "  " << prog << " --verify HZX42\n";
}

} // namespace

// ---------------------------------------------------------------------------
// Entry point
// ---------------------------------------------------------------------------

/**
 * main — resolve file paths, parse arguments, dispatch.
 *
 * Path resolution walks upward from the executable's directory so the
 * binary works whether it is invoked from `tests/galonku-flow/`, from
 * the repo root, or from anywhere else on the system. It tries multiple
 * candidate locations for both `cipher_tool` and `orders.txt` and stops
 * at the first that exists.
 *
 * Argument dispatch:
 *   <id_order>        → full_flow()
 *   --verify <token>  → admin_verify()
 *   -h | --help       → usage(), exit 0
 *   anything else     → usage(), exit 1
 */
int main(int argc, char** argv) {
    const std::filesystem::path self_dir =
        std::filesystem::weakly_canonical(argv[0]).parent_path();

    auto find_file = [](const std::filesystem::path& self_dir,
                        const std::vector<std::filesystem::path>& rels)
        -> std::filesystem::path {
        for (const auto& rel : rels) {
            auto p = self_dir / rel;
            std::error_code ec;
            if (std::filesystem::exists(p, ec) && !ec) {
                return std::filesystem::weakly_canonical(p);
            }
        }
        return {};
    };

    const auto tool = find_file(self_dir, {
        "../../../build/cipher_tool",
        "../../build/cipher_tool",
        "../build/cipher_tool",
        "./build/cipher_tool",
    });

    const auto orders_file = find_file(self_dir, {
        "../orders.txt",
        "orders.txt",
        "../../tests/galonku-flow/orders.txt",
    });

    if (tool.empty()) {
        std::cerr << "ERROR: cipher_tool not found\n"
                  << "  searched from: " << self_dir << "\n"
                  << "  run 'make' from repo root first\n";
        return 1;
    }

    if (orders_file.empty()) {
        std::cerr << "ERROR: orders.txt not found\n"
                  << "  searched from: " << self_dir << "\n";
        return 1;
    }

    const auto orders = load_orders(orders_file);
    if (orders.empty()) {
        std::cerr << "ERROR: orders.txt is empty or malformed: " << orders_file << "\n";
        return 1;
    }

    if (argc < 2) {
        usage(argv[0]);
        return 1;
    }

    const std::string_view mode = argv[1];

    if (mode == "--verify") {
        if (argc < 3) {
            std::cerr << "ERROR: --verify needs <token>\n";
            usage(argv[0]);
            return 1;
        }
        return admin_verify(orders, tool, argv[2]);
    }

    if (mode == "-h" || mode == "--help") {
        usage(argv[0]);
        return 0;
    }

    int id = 0;
    try {
        id = std::stoi(std::string(mode));
    } catch (...) {
        std::cerr << "ERROR: id_order must be an integer\n";
        return 1;
    }
    if (id <= 0) {
        std::cerr << "ERROR: id_order must be positive\n";
        return 1;
    }

    return full_flow(orders, tool, id);
}
