#pragma once

#include "types.hpp"

#include <filesystem>
#include <vector>

namespace galonku {

/**
 * admin_verify — decrypt a token and validate against orders.
 *
 * Returns:
 *   0  VALID (order matched)
 *   3  INVALID (any failure)
 */
int admin_verify(
    const std::vector<Order>& orders,
    const std::filesystem::path& tool,
    const std::string& token
);

/**
 * full_flow — simulate agent invoice generation, then hand the
 * generated token to admin_verify().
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
);

} // namespace galonku
