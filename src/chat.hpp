#pragma once

#include <nlohmann/json.hpp>

#include <string>

namespace ask {

void reply(const std::string& model, nlohmann::json& history);

}
