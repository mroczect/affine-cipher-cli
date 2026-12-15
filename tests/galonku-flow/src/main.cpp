#include "cli.hpp"
#include "flow.hpp"
#include "orders.hpp"
#include "utils.hpp"

#include <filesystem>
#include <iostream>
#include <string_view>
#include <vector>

namespace galonku {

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

} // namespace galonku

int main(int argc, char** argv) {
    using namespace galonku;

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

    // --verify harus menerima TEPAT satu argumen (token).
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

    // Parse integer dengan ketat — menolak trailing characters ("42x"),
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
