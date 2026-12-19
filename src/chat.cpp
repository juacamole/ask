#include "chat.hpp"
#include "term.hpp"

#include <httplib.h>

#include <cstdlib>

namespace ask {

namespace {

using json = nlohmann::json;

std::string base_url() {
    const char* url = std::getenv("ASK_URL");
    return url ? url : "http://127.0.0.1:8080";
}

}

void reply(const std::string& model, json& history) {
    std::string buf, answer;
    httplib::Client cli(base_url());
    cli.set_read_timeout(600);
    json body = {{"model", model}, {"messages", history}, {"stream", true}};
    auto res = cli.Post("/v1/chat/completions", {}, body.dump(), "application/json", [&](const char* data, size_t n) {
        buf.append(data, n);
        for (size_t nl; (nl = buf.find('\n')) != std::string::npos; buf.erase(0, nl + 1)) {
            auto j = buf.starts_with("data: {") ? json::parse(buf.substr(6, nl - 6), nullptr, false) : json();
            if (!j.is_object()) continue;
            auto delta = j.value("/choices/0/delta"_json_pointer, json::object());
            if (auto t = delta.value("content", json()); t.is_string()) {
                answer += t.get<std::string>();
                out(t.get<std::string>());
            }
        }
        return !interrupted;
    });

    if (interrupted) out(color::dim, "\n[interrupted]", color::reset, "\n\n");
    else if (!res) return out(color::error, "request failed: ", httplib::to_string(res.error()), color::reset, "\n\n");
    else if (res->status != 200) return out(color::error, "HTTP ", res->status, " ", buf, color::reset, "\n\n");
    else out("\n\n");

    if (answer.empty()) {
        history.erase(history.end() - 1);
        return;
    }
    history.push_back({{"role", "assistant"}, {"content", answer}});
}

}
