/**
 * galonku_flow.cpp
 *
 * GalonKu invoice token verification — end-to-end simulation.
 */

#include <algorithm>
#include <cctype>
#include <charconv>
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
    #ifndef WIFEXITED
    #define WIFEXITED(status) (((status) & 0xFF) == 0)
    #endif
    #ifndef WEXITSTATUS
    #define WEXITSTATUS(status) (((status) >> 8) & 0xFF)
    #endif
#endif

namespace {

struct Order {
    int id = 0;
    std::string customer;
    int total = 0;
    std::string date;
};

struct PipeResult {
    std::string out;
    int exit_code = -1;
};

std::string trim(std::string_view sv) {
    size_t s = 0, e = sv.size();
    while (s < e && std::isspace(static_cast<unsigned char>(sv[s]))) ++s;
    while (e > s && std::isspace(static_cast<unsigned char>(sv[e - 1]))) --e;
    return std::string(sv.substr(s, e - s));
}

/**
 * parseOrderID — parse a string_view as a strict base-10 integer.
 *
 * Unlike std::stoi, this rejects:
 *   - trailing characters ("42x")
 *   - leading whitespace
 *   - overflow
 *
 * Returns true and sets `out` on success, false otherwise.
 */
bool parseOrderID(std::string_view s, int& out) noexcept {
    if (s.empty()) return false;
    int value = 0;
    const auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), value);
    if (ec != std::errc{} || ptr != s.data() + s.size()) return false;
    out = value;
    return true;
}

/**
 * shell_quote — wrap a string in single quotes for safe shell passing.
 *
 * Escapes embedded single quotes via the standard trick:
 *   'foo'bar' → 'foo'\''bar'
 *
 * This is required because popen() invokes /bin/sh, and unquoted tokens
 * with shell metacharacters ($, `, \, etc.) would be expanded.
 */
std::string shell_quote(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 2);
    out.push_back('\'');
    for (char c : s) {
        if (c == '\'') out += "'\\''";
        else out.push_back(c);
    }
    out.push_back('\'');
    return out;
}

void emit(std::string_view role, std::string_view key, std::string_view val) {
    std::cout << std::left
              << std::setw(8)  << role
              << std::setw(10) << key
              << val
              << "\n";
}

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
            int id_val = 0, total_val = 0;
            if (parseOrderID(s_id, id_val) && parseOrderID(s_total, total_val)) {
                o.id = id_val;
                o.total = total_val;
                res.push_back(o);
            }
        }
    }
    return res;
}

std::optional<Order> find_order(const std::vector<Order>& v, int id) {
    for (const auto& o : v) if (o.id == id) return o;
    return std::nullopt;
}

int admin_verify(
    const std::vector<Order>& orders,
    const std::filesystem::path& tool,
    const std::string& token
) {
    emit("admin", "verify", token);

    // [FIX] Quote token to prevent shell expansion/injection.
    const std::string cmd = tool.string() + " decrypt " + shell_quote(token) + " 15 4 2>/dev/null";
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

    int id = 0;
    if (!parseOrderID(id_str, id)) {
        emit("admin", "result", "INVALID (malformed ID)");
        return 3;
    }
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

    // The "ORD<id>" literal contains only digits + letters; shell_quote is
    // still applied for consistency and defense in depth.
    const std::string enc_cmd =
        tool.string() + " encrypt " + shell_quote("ORD" + std::to_string(id_order)) + " 15 4 2>/dev/null";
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

    // [FIX] --verify harus menerima TEPAT satu argumen (token).
    // argc == 3 berarti: prog, --verify, token
    if (mode == "--verify") {
        if (argc != 3) {
            std::cerr << "ERROR: --verify needs exactly one <token>\n";
            usage(argv[0]);
            return 1;
        }
        return admin_verify(orders, tool, argv[2]);
    }

    if (mode == "-h" || mode == "--help") {
        usage(argv[0]);
        return 0;
    }

    // [FIX] Parse integer dengan ketat — menolak trailing characters ("42x"),
    // overflow, dan string non-integer.
    int id = 0;
    if (!parseOrderID(mode, id)) {
        std::cerr << "ERROR: id_order must be an integer\n";
        return 1;
    }
    if (id <= 0) {
        std::cerr << "ERROR: id_order must be positive\n";
        return 1;
    }

    return full_flow(orders, tool, id);
}
