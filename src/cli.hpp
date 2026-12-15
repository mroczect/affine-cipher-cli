#pragma once

/**
 * cli — command-line driver for the affine cipher tool.
 *
 * The single entry point is run(), which parses argv, dispatches to the
 * appropriate handler, and returns the process exit code. main() simply
 * returns the result of run().
 *
 * Exit code contract:
 *   0  Success (validate/encrypt/decrypt succeeded)
 *   1  Argument error (missing args, unknown command, unparseable int)
 *   2  Cipher error (invalid key: gcd(a, 26) != 1)
 *
 * Output is designed to be both human-readable and machine-parseable.
 * Every result includes a `hasil      : <value>` line where `<value>` is
 * the computed string. Downstream tools (e.g. the galonku-flow simulation)
 * grep for that marker to extract the result.
 */
namespace cli {

/**
 * run — parse argv, dispatch, return exit code.
 *
 * The [[nodiscard]] attribute is deliberately omitted: main() legitimately
 * uses the return value as its exit code, and other callers are expected
 * to use it, not discard it.
 */
[[nodiscard]] int run(int argc, char** argv);

} // namespace cli
