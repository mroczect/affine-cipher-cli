#pragma once

#include <string>

namespace galonku {

/**
 * Order — one row from orders.txt (stand-in for the `orders` table).
 */
struct Order {
    int id = 0;
    std::string customer;
    int total = 0;
    std::string date;
};

/**
 * PipeResult — captured stdout + exit code from a shell command.
 */
struct PipeResult {
    std::string out;
    int exit_code = -1;
};

} // namespace galonku
