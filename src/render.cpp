#include "render.hpp"
#include "term.hpp"

#include <utility>

namespace ask {

void Renderer::feed(const std::string& text) {
    for (char c : text) put(c);
}

void Renderer::finish() {
    flush();
    out(color::reset, code_ ? "\n" : "");
    *this = Renderer{};
}

void Renderer::style() { out(color::reset, code_ || inline_ ? color::code : ""); }

void Renderer::flush() {
    for (char c : std::exchange(pending_, "")) emit(c);
}

void Renderer::put(char c) {
    if (fence_line_) {
        if (c != '\n') {
            if (code_) lang_ += c;
            return;
        }
        fence_line_ = false;
        bol_ = true;
        if (code_) out(color::frame, "╭─ ", lang_.empty() ? "code" : lang_.c_str(), "\n");
        else out("\n");
        style();
        return;
    }
    if (bol_ && (c == '`' || !pending_.empty())) {
        pending_ += c;
        if (pending_ == "```") {
            pending_.clear();
            bol_ = false;
            code_ = !code_;
            fence_line_ = true;
            lang_.clear();
            if (!code_) out(color::frame, "╰────", color::reset);
        } else if (c != '`') {
            bol_ = false;
            flush();
        }
        return;
    }
    emit(c);
}

void Renderer::emit(char c) {
    if (bol_ && code_) {
        out(color::frame, "│ ");
        style();
    }
    bol_ = c == '\n';
    if (bol_ && inline_) {
        inline_ = false;
        style();
    }
    if (c == '`' && !code_) {
        inline_ = !inline_;
        style();
    } else {
        out(c);
    }
}

}
