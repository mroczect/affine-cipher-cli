#include "orders.hpp"
#include "utils.hpp"

#include <fstream>
#include <sstream>
#include <string>

namespace galonku {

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

} // namespace galonku
