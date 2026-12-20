#include "allam.hpp"
#include "term.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <thread>

namespace ask {

namespace {

using json = nlohmann::json;
using namespace std::chrono;

std::string sh(const std::string& cmd) {
    std::string s;
    if (FILE* p = popen((cmd + " 2>/dev/null").c_str(), "r")) {
        for (int c; (c = fgetc(p)) != EOF;) s += static_cast<char>(c);
        pclose(p);
    }
    return s;
}

json models() {
    auto j = json::parse(sh("allam ls"), nullptr, false);
    return j.is_object() ? j.value("models", json::array()) : json::array();
}

bool is_loaded(const std::string& id) {
    for (auto& m : models())
        if (m.value("id", "") == id && m.value("status", "") == "loaded") return true;
    return false;
}

bool load(const std::string& id) {
    std::thread([id] { sh("allam load '" + id + "'"); }).detach();
    auto start = steady_clock::now();
    for (int i = 0; !is_loaded(id); ++i) {
        auto secs = duration_cast<seconds>(steady_clock::now() - start).count();
        if (interrupted || secs > 15 * 60) {
            out("\r\033[K");
            return false;
        }
        out("\r", color::accent, std::string("⠋⠙⠹⠸⠼⠴⠦⠧⠇⠏").substr(i % 10 * 3, 3), color::reset, " loading ", id, " ",
            color::dim, secs, "s", color::reset);
        std::this_thread::sleep_for(250ms);
    }
    out("\r\033[K");
    return true;
}

}

std::string pick_model(bool force) {
    std::vector<std::string> ids, items, loaded;
    for (auto& m : models()) {
        std::string id = m.value("id", "");
        bool on = m.value("status", "") == "loaded";
        ids.push_back(id);
        items.push_back(id + (on ? "  ●" : ""));
        if (on) loaded.push_back(id);
    }
    if (ids.empty()) {
        out(color::error, "no models from `allam ls` (is allam running?)", color::reset, "\n");
        return "";
    }
    if (!force && loaded.size() == 1) return loaded[0];
    if (!force && loaded.size() > 1) {
        int i = menu("Choose a model:", loaded);
        return i < 0 ? "" : loaded[i];
    }
    int i = menu(loaded.empty() ? "No model loaded. Load one:" : "Switch model:", items);
    if (i < 0) return "";
    if (std::ranges::count(loaded, ids[i]) || load(ids[i])) return ids[i];
    out(color::error, "failed to load ", ids[i], color::reset, "\n");
    return "";
}

}
