#include "cli.hpp"

/**
 * main — delegate to cli::run().
 *
 * The CLI driver returns the process exit code; main() forwards it
 * verbatim. Keeping main() trivial makes the whole tool testable:
 * cli::run() can be invoked directly from unit tests with a synthetic
 * argv without spawning a subprocess.
 */
int main(int argc, char** argv) {
    return cli::run(argc, argv);
}
