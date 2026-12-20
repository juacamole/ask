#pragma once

#include <csignal>
#include <iostream>
#include <string>
#include <vector>

namespace ask {

namespace color {
constexpr auto reset = "\033[0m", dim = "\033[2m", bold = "\033[1m", accent = "\033[36m", error = "\033[31m",
               think = "\033[3;38;5;245m", code = "\033[38;5;179m", frame = "\033[38;5;240m";
}

extern volatile std::sig_atomic_t interrupted;

template <class... T> void out(const T&... args) { (std::cout << ... << args) << std::flush; }

int menu(const std::string& title, const std::vector<std::string>& items, int sel = 0);

}
