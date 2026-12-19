#include "allam.hpp"
#include "chat.hpp"
#include "term.hpp"

#include <nlohmann/json.hpp>

#include <csignal>

using namespace ask;

namespace {

void status(const std::string& model) { out(color::dim, "model: ", color::reset, color::bold, model, color::reset); }

}

int main() {
    struct sigaction sa {};
    sa.sa_handler = [](int) { interrupted = 1; };
    sigaction(SIGINT, &sa, nullptr);

    std::string model = pick_model();
    if (model.empty()) return 1;
    status(model);
    out(color::dim, "   /model · /clear · /exit · Ctrl-C stop reply", color::reset, "\n\n");

    auto history = nlohmann::json::array();
    for (std::string line;;) {
        interrupted = 0;
        out(color::accent, color::bold, "› ", color::reset);
        if (!std::getline(std::cin, line) || line == "/exit") break;
        if (line.empty()) continue;
        if (line == "/clear") {
            history.clear();
            out(color::dim, "cleared", color::reset, "\n\n");
            continue;
        }
        if (line == "/model") {
            if (auto m = pick_model(true); !m.empty() && m != model) {
                model = m;
                history.clear();
            }
            status(model);
            out("\n\n");
            continue;
        }
        out("\n");
        history.push_back({{"role", "user"}, {"content", line}});
        reply(model, history);
    }
    out("\n");
}
