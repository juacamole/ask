#pragma once

#include <nlohmann/json.hpp>

#include <string>
#include <vector>

namespace ask {

std::vector<std::string> effort_levels(const std::string& model);
void reply(const std::string& model, const std::string& effort, nlohmann::json& history);

}
