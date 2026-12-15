#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <sys/wait.h>
#include <vector>

namespace {

struct Order {
    int id = 0;
    std::string customer;
    int total = 0;
    std::string date;
};

std::string trim(std::string_view sv) {
    size_t s = 0, e = sv.size();
    while (s < e && std::isspace(static_cast<unsigned char>(sv[s]))) ++s;
    while (e > s && std::isspace(static_cast<unsigned char>(sv[e - 1]))) --e;
    return std::string(sv.substr(s, e - s));
}

struct PipeResult {
    std::string out;
    int exit_code = -1;
};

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
            try {
                o.id = std::stoi(s_id);
                o.total = std::stoi(s_total);
                res.push_back(o);
            } catch (...) {}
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
    std::cout << "[ADMIN] Verifying token: " << token << "\n";

    const std::string cmd = tool.string() + " decrypt " + token + " 15 4 2>/dev/null";
    const auto r = run_pipe(cmd);

    if (r.exit_code != 0) {
        std::cout << "[ADMIN] INVALID: cipher_tool failed (exit " << r.exit_code << ")\n";
        return 3;
    }

    const auto plain_opt = extract_hasil(r.out);
    if (!plain_opt) {
        std::cout << "[ADMIN] INVALID: cannot parse decrypted output\n";
        return 3;
    }

    const std::string& plain = *plain_opt;
    std::cout << "  Decrypted : " << plain << "\n";

    if (plain.rfind("ORD", 0) != 0) {
        std::cout << "[ADMIN] INVALID: prefix not 'ORD'\n";
        return 3;
    }

    const std::string id_str = plain.substr(3);
    if (id_str.empty() ||
        !std::all_of(id_str.begin(), id_str.end(),
                     [](unsigned char c) { return std::isdigit(c); })) {
        std::cout << "[ADMIN] INVALID: malformed ID\n";
        return 3;
    }

    const int id = std::stoi(id_str);
    std::cout << "  Extracted : order #" << id << "\n";

    const auto db_opt = find_order(orders, id);
    if (!db_opt) {
        std::cout << "[ADMIN] INVALID: order #" << id << " not found in database\n";
        std::cout << "  (Token forged, from wrong key, or non-existent order)\n";
        return 3;
    }

    std::cout << "\n[ADMIN] VALID \u2713\n";
    std::cout << "  Order #" << db_opt->id << "\n";
    std::cout << "  Customer  : " << db_opt->customer << "\n";
    std::cout << "  Total     : Rp " << db_opt->total << "\n";
    std::cout << "  Date      : " << db_opt->date << "\n";
    return 0;
}

int full_flow(
    const std::vector<Order>& orders,
    const std::filesystem::path& tool,
    int id_order
) {
    std::cout << "============================================\n";
    std::cout << "  GALONKU INVOICE FLOW (simulation)\n";
    std::cout << "============================================\n\n";

    // ===== AGENT SIDE =====
    std::cout << "[AGENT] Creating invoice for order #" << id_order << "\n";

    const auto order_opt = find_order(orders, id_order);
    if (!order_opt) {
        std::cout << "[AGENT] ERROR: order #" << id_order << " not found in database\n";
        return 1;
    }

    const Order& o = *order_opt;
    std::cout << "  Customer   : " << o.customer << "\n";
    std::cout << "  Total      : Rp " << o.total << "\n";
    std::cout << "  Date       : " << o.date << "\n";
    std::cout << "  Invoice#   : INV-" << o.date << "-" << o.id << "\n";

    const std::string enc_cmd =
        tool.string() + " encrypt ORD" + std::to_string(id_order) + " 15 4 2>/dev/null";
    const auto enc = run_pipe(enc_cmd);

    if (enc.exit_code != 0) {
        std::cout << "[AGENT] ERROR: cipher_tool failed (exit " << enc.exit_code << ")\n";
        return 2;
    }

    const auto token_opt = extract_hasil(enc.out);
    if (!token_opt) {
        std::cout << "[AGENT] ERROR: cannot parse token\n";
        return 2;
    }

    const std::string& token = *token_opt;
    std::cout << "  Token      : " << token << "  (a=15, b=4)\n";
    std::cout << "  [Token printed on invoice]\n\n";

    // ===== ADMIN SIDE =====
    std::cout << "[ADMIN] Receives invoice, reads token: " << token << "\n\n";
    return admin_verify(orders, tool, token);
}

void usage(const char* prog) {
    std::cout << "Usage:\n";
    std::cout << "  " << prog << " <id_order>       # full flow (agent + admin)\n";
    std::cout << "  " << prog << " --verify <token> # admin-only verify\n";
    std::cout << "\nExamples:\n";
    std::cout << "  " << prog << " 42\n";
    std::cout << "  " << prog << " --verify GZX42\n";
    std::cout << "  " << prog << " --verify HZX42   # tampered token\n";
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
        std::cerr << "ERROR: cipher_tool not found\n";
        std::cerr << "  Searched from: " << self_dir << "\n";
        std::cerr << "  Run 'make' from repo root first.\n";
        return 1;
    }

    if (orders_file.empty()) {
        std::cerr << "ERROR: orders.txt not found\n";
        std::cerr << "  Searched from: " << self_dir << "\n";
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
        std::cerr << "ERROR: id_order must be integer\n";
        return 1;
    }
    if (id <= 0) {
        std::cerr << "ERROR: id_order must be positive\n";
        return 1;
    }

    return full_flow(orders, tool, id);
}
