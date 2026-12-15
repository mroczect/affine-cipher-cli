#pragma once

#include "types.hpp"

#include <filesystem>
#include <optional>
#include <vector>

namespace galonku {

/**
 * load_orders — read orders.txt into a vector<Order>.
 *
 * Format: id,customer,total,date (CSV). Lines starting with '#' and blank
 * lines are skipped. Rows with non-integer id or total are silently dropped.
 *
 * Returns an empty vector if the file cannot be opened.
 */
std::vector<Order> load_orders(const std::filesystem::path& p);

/**
 * find_order — linear search for an order by id.
 */
std::optional<Order> find_order(const std::vector<Order>& v, int id);

} // namespace galonku
