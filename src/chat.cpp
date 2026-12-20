#include "chat.hpp"
#include "render.hpp"
#include "term.hpp"

#include <httplib.h>

#include <chrono>
#include <cstdlib>
#include <format>
#include <map>
#include <regex>

namespace ask {

namespace {

using json = nlohmann::json;

std::string base_url() {
    const char* url = std::getenv("ASK_URL");
    return url ? url : "http://127.0.0.1:8080";
}

json props(const std::string& model) {
    static std::map<std::string, json> cache;
    if (cache.contains(model)) return cache[model];
    auto res = httplib::Client(base_url()).Get("/props?model=" + httplib::encode_query_component(model));
    auto j = res && res->status == 200 ? json::parse(res->body, nullptr, false) : json();
    return j.is_object() ? cache[model] = j : json::object();
}

std::string k(int n) {
    if (n < 1000) return std::to_string(n);
    return n < 100000 ? std::format("{:.1f}K", n / 1e3) : std::format("{:.0f}K", n / 1e3);
}

std::string metrics(const json& timings, const std::string& model, double secs) {
    if (timings.empty()) return std::format("{:.1f}s", secs);
    auto t = [&](const char* key) { return timings.value(key, 0.0); };
    int cached = t("cache_n"), prompt = t("prompt_n"), gen = t("predicted_n"), used = cached + prompt + gen;
    int max = props(model).value("/default_generation_settings/n_ctx"_json_pointer, 0);
    auto line = std::format("{:.1f} tok/s · {} tok · prompt {} new + {} cached @ {:.0f} tok/s · {:.1f}s · ctx {}",
                            t("predicted_per_second"), gen, k(prompt), k(cached), t("prompt_per_second"), secs, k(used));
    if (max) line += std::format("/{} ({:.1f}%)", k(max), 100.0 * used / max);
    return line;
}

std::string error_message(const httplib::Result& res, const std::string& body) {
    if (!res) return "request failed: " + httplib::to_string(res.error());
    auto j = json::parse(body, nullptr, false);
    std::string msg = j.is_object() ? j.value("/error/message"_json_pointer, body) : body;
    if (auto p = msg.rfind("Error: "); p != std::string::npos) msg.erase(0, p + 7);
    return std::format("HTTP {}: {}", res->status, msg);
}

json request(const std::string& model, const std::string& effort, const json& history) {
    json body = {{"model", model}, {"messages", history}, {"stream", true}};
    if (effort.empty()) return body;
    char* end;
    double value = std::strtod(effort.c_str(), &end);
    body["chat_template_kwargs"]["reasoning_effort"] = *end ? json(effort) : json(value);
    if (effort == "off") body["chat_template_kwargs"]["enable_thinking"] = false;
    return body;
}

}

std::vector<std::string> effort_levels(const std::string& model) {
    std::string tmpl = props(model).value("chat_template", ""), list;
    std::smatch m;
    if (std::regex_search(tmpl, m, std::regex(R"(reasoning_effort\s+(?:not\s+)?in\s*\(([^)]*)\))"))) list = m[1];
    std::vector<std::string> levels{"default"};
    std::regex quoted(R"(['"]([^'"]+)['"])");
    for (std::sregex_iterator it(list.begin(), list.end(), quoted), end; it != end; ++it) levels.push_back((*it)[1]);
    return levels;
}

void reply(const std::string& model, const std::string& effort, json& history) {
    Renderer renderer;
    std::string buf, answer, reasoning;
    json timings = json::object();
    auto start = std::chrono::steady_clock::now();
    httplib::Client cli(base_url());
    cli.set_read_timeout(600);
    auto body = request(model, effort, history).dump();
    auto res = cli.Post("/v1/chat/completions", {}, body, "application/json", [&](const char* data, size_t n) {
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
    bool ok = res && res->status == 200;

    if (interrupted) out(color::dim, "\n[interrupted]", color::reset, "\n\n");
    else if (!ok) out(color::error, error_message(res, buf), color::reset, "\n\n");
    else out("\n\n", color::dim, "  ", metrics(timings, model, secs), color::reset, "\n\n");

    if (answer.empty() || (!ok && !interrupted)) {
        history.erase(history.end() - 1);
        return;
    }
    json msg = {{"role", "assistant"}, {"content", answer}};
    if (!reasoning.empty() && !interrupted) msg["reasoning_content"] = reasoning;
    history.push_back(msg);
}

}
