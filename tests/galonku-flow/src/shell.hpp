#pragma once

#include "types.hpp"

#include <optional>
#include <string>

namespace galonku {

/**
 * shell_quote — wrap a string in single quotes for safe shell passing.
 *
 * Escapes embedded single quotes via the standard trick:
 *   'foo'bar' → 'foo'\''bar'
 *
 * Required because popen() invokes /bin/sh, and unquoted tokens with
 * shell metacharacters ($, `, \, etc.) would otherwise be expanded.
 */
std::string shell_quote(const std::string& s);

/**
 * run_pipe — execute a shell command and capture its stdout.
 */
PipeResult run_pipe(const std::string& cmd);

/**
 * extract_hasil — parse the "hasil :" line from cipher_tool's stdout.
 *
 * Returns std::nullopt if the marker is absent or output is empty.
 */
std::optional<std::string> extract_hasil(const std::string& out);

} // namespace galonku
