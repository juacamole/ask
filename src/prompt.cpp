#include "prompt.hpp"
#include "term.hpp"

#include <readline/history.h>
#include <readline/readline.h>

#include <format>
#include <poll.h>
#include <unistd.h>

namespace ask {

namespace {

std::optional<std::string> line;
bool done = false;

void accept(char* text) {
    if (text) line = text;
    free(text);
    done = true;
    rl_callback_handler_remove();
}

}

std::optional<std::string> read_line() {
    if (!isatty(0)) {
        std::string q;
        out("› ");
        return std::getline(std::cin, q) ? std::optional(q) : std::nullopt;
    }
    static const auto prompt = std::format("\001{}{}\002› \001{}\002", color::accent, color::bold, color::reset);
    rl_catch_signals = 0;
    line.reset();
    done = false;
    rl_callback_handler_install(prompt.c_str(), accept);
    for (pollfd p{0, POLLIN, 0}; !done && !interrupted;)
        if (poll(&p, 1, -1) > 0) rl_callback_read_char();
    if (interrupted) {
        rl_callback_handler_remove();
        line.reset();
    }
    if (!line) out("\n");
    else if (!line->empty()) add_history(line->c_str());
    return line;
}

}
