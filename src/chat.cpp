#include "chat.hpp"
#include "render.hpp"
#include "term.hpp"

#include <httplib.h>

#include <chrono>
#include <cstdlib>
#include <format>

namespace ask {

namespace {

using json = nlohmann::json;

std::string base_url() {
    const char* url = std::getenv("ASK_URL");
    return url ? url : "http://127.0.0.1:8080";
}

std::string metrics(const json& timings, double secs) {
    if (timings.empty()) return std::format("{:.1f}s", secs);
    auto t = [&](const char* key) { return timings.value(key, 0.0); };
    return std::format("{:.1f} tok/s · {} tok · prompt {} tok @ {:.0f} tok/s · {:.1f}s", t("predicted_per_second"),
                       int(t("predicted_n")), int(t("prompt_n")), t("prompt_per_second"), secs);
}

}

void reply(const std::string& model, json& history) {
    Renderer renderer;
    std::string buf, answer, reasoning;
    json timings = json::object();
    auto start = std::chrono::steady_clock::now();
    httplib::Client cli(base_url());
    cli.set_read_timeout(600);
    json body = {{"model", model}, {"messages", history}, {"stream", true}};
    auto res = cli.Post("/v1/chat/completions", {}, body.dump(), "application/json", [&](const char* data, size_t n) {
        buf.append(data, n);
        for (size_t nl; (nl = buf.find('\n')) != std::string::npos; buf.erase(0, nl + 1)) {
            auto j = buf.starts_with("data: {") ? json::parse(buf.substr(6, nl - 6), nullptr, false) : json();
            if (!j.is_object()) continue;
            timings = j.value("timings", timings);
            auto delta = j.value("/choices/0/delta"_json_pointer, json::object());
            if (auto t = delta.value("reasoning_content", json()); t.is_string()) {
                out(reasoning.empty() ? color::think : "", t.get<std::string>());
                reasoning += t.get<std::string>();
            }
            if (auto t = delta.value("content", json()); t.is_string()) {
                std::string s = t;
                if (!reasoning.empty() && answer.empty()) {
                    s.erase(0, s.find_first_not_of('\n'));
                    if (s.empty()) continue;
                    out(color::reset, "\n\n");
                }
                answer += s;
                renderer.feed(s);
            }
        }
        return !interrupted;
    });
    renderer.finish();
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();

    if (interrupted) out(color::dim, "\n[interrupted]", color::reset, "\n\n");
    else if (!res) return out(color::error, "request failed: ", httplib::to_string(res.error()), color::reset, "\n\n");
    else if (res->status != 200) return out(color::error, "HTTP ", res->status, " ", buf, color::reset, "\n\n");
    else out("\n\n", color::dim, "  ", metrics(timings, secs), color::reset, "\n\n");

    if (answer.empty()) {
        history.erase(history.end() - 1);
        return;
    }
    json msg = {{"role", "assistant"}, {"content", answer}};
    if (!reasoning.empty() && !interrupted) msg["reasoning_content"] = reasoning;
    history.push_back(msg);
}

}
