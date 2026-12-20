#include "term.hpp"

#include <termios.h>
#include <unistd.h>

namespace ask {

volatile std::sig_atomic_t interrupted = 0;

int menu(const std::string& title, const std::vector<std::string>& items, int sel) {
    termios old, raw;
    tcgetattr(0, &old);
    raw = old;
    raw.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(0, TCSANOW, &raw);
    int n = items.size();
    auto draw = [&] {
        for (int i = 0; i < n; ++i)
            out("\r\033[K", i == sel ? std::string(color::accent) + " ❯ " : "   ", i + 1, ". ", items[i], color::reset, "\n");
    };
    out("\033[?25l", color::bold, title, color::reset, "\n");
    draw();
    for (char c, seq[2];;) {
        if (read(0, &c, 1) != 1 || c == 'q' || c == '\x04') {
            sel = -1;
            break;
        }
        if (c == '\n' || c == '\r') break;
        if (c == '\033' && read(0, seq, 2) == 2 && seq[0] == '[')
            sel = (sel + n + (seq[1] == 'B') - (seq[1] == 'A')) % n;
        bool digit = c >= '1' && c <= '9' && c - '1' < n;
        if (digit) sel = c - '1';
        out("\033[", n, "A");
        draw();
        if (digit) break;
    }
    tcsetattr(0, TCSANOW, &old);
    out("\033[?25h");
    return sel;
}

}
