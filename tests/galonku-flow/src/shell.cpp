#include "shell.hpp"
#include "utils.hpp"

#include <cstdio>
#include <sstream>

#ifdef _WIN32
    #include <process.h>
    #ifndef WIFEXITED
    #define WIFEXITED(status) (((status) & 0xFF) == 0)
    #endif
    #ifndef WEXITSTATUS
    #define WEXITSTATUS(status) (((status) >> 8) & 0xFF)
    #endif
#endif

namespace galonku {

std::string shell_quote(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 2);
    out.push_back('\'');
    for (char c : s) {
        if (c == '\'') out += "'\\''";
        else out.push_back(c);
    }
    out.push_back('\'');
    return out;
}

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

} // namespace galonku
