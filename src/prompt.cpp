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

int insert_newline(int, int) {
    rl_insert_text("\n");
    return 0;
}

int interrupt(int, int) {
    interrupted = 1;
    return 0;
}

void setup() {
    rl_catch_signals = 0;
    for (auto seq : {"\n", "\\e\\r", "\\e[13;2u", "\\e[13;3u", "\\e[13;5u", "\\e[27;2;13~", "\\e[27;5;13~"})
        rl_bind_keyseq(seq, insert_newline);
    rl_bind_keyseq("\\e[99;5u", interrupt);
    for (char c = 'a'; c <= 'z'; ++c) {
        if (c != 'c') rl_macro_bind(std::format("\\e[{};5u", int(c)).c_str(), std::format("\\C-{}", c).c_str(), rl_get_keymap());
        rl_macro_bind(std::format("\\e[{};3u", int(c)).c_str(), std::format("\\e{}", c).c_str(), rl_get_keymap());
    }
}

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
    static bool ready = false;
    if (!ready) setup(), ready = true;
    static const auto prompt = std::format("\001{}{}\002› \001{}\002", color::accent, color::bold, color::reset);
    line.reset();
    done = false;
    out("\033[>1u\033[>4;1m");
    rl_callback_handler_install(prompt.c_str(), accept);
    for (pollfd p{0, POLLIN, 0}; !done && !interrupted;)
        if (poll(&p, 1, -1) > 0) rl_callback_read_char();
    if (interrupted) {
        rl_callback_handler_remove();
        line.reset();
    }
    out("\033[<u\033[>4;0m");
    if (!line) out("\n");
    else if (!line->empty()) add_history(line->c_str());
    return line;
}

}
