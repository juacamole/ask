#include "allam.hpp"
#include "chat.hpp"
#include "prompt.hpp"
#include "term.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <csignal>

using namespace ask;

namespace {

void status(const std::string& model, const std::string& effort) {
    out(color::dim, "model: ", color::reset, color::bold, model, color::reset, color::dim, " · effort: ", color::reset,
        color::bold, effort.empty() ? "default" : effort, color::reset);
}

std::string choose_effort(const std::string& model, const std::string& effort, std::string arg) {
    arg.erase(0, arg.find_first_not_of(' '));
    if (arg.empty()) {
        auto levels = effort_levels(model);
        if (levels.size() == 1) {
            out(color::dim, "no levels found in the chat template, use /effort <value>", color::reset, "\n");
            return effort;
        }
        int cur = std::ranges::find(levels, effort.empty() ? "default" : effort) - levels.begin();
        int i = menu("Effort:", levels, cur % levels.size());
        if (i < 0) return effort;
        arg = levels[i];
    }
    return arg == "default" ? "" : arg;
}

}

int main() {
    struct sigaction sa {};
    sa.sa_handler = [](int) { interrupted = 1; };
    sigaction(SIGINT, &sa, nullptr);

    std::string model = pick_model(), effort;
    if (model.empty()) return 1;
    status(model, effort);
    out(color::dim, "   /model · /effort · /clear · /exit · Ctrl-C stop reply", color::reset, "\n\n");

    auto history = nlohmann::json::array();
    while (true) {
        interrupted = 0;
        auto line = read_line();
        if (!line || *line == "/exit") break;
        if (line->empty()) continue;
        if (*line == "/clear") {
            history.clear();
            out(color::dim, "cleared", color::reset, "\n\n");
            continue;
        }
        if (*line == "/model") {
            if (auto m = pick_model(true); !m.empty() && m != model) {
                model = m;
                effort.clear();
                history.clear();
            }
            status(model, effort);
            out("\n\n");
            continue;
        }
        if (*line == "/effort" || line->starts_with("/effort ")) {
            effort = choose_effort(model, effort, line->substr(7));
            status(model, effort);
            out("\n\n");
            continue;
        }
        out("\n");
        history.push_back({{"role", "user"}, {"content", *line}});
        reply(model, effort, history);
    }
    out("\n");
}
