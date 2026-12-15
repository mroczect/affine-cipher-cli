#include "flow.hpp"
#include "orders.hpp"
#include "shell.hpp"
#include "utils.hpp"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>

namespace galonku {

int admin_verify(
    const std::vector<Order>& orders,
    const std::filesystem::path& tool,
    const std::string& token
) {
    emit("admin", "verify", token);

    // Quote token to prevent shell expansion/injection.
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

} // namespace galonku
