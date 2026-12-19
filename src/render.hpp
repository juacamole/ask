#pragma once

#include <string>

namespace ask {

class Renderer {
public:
    void feed(const std::string& text);
    void finish();

private:
    void put(char c);
    void emit(char c);
    void flush();
    void style();

    bool bol_ = true, code_ = false, inline_ = false, fence_line_ = false;
    std::string pending_, lang_;
};

}
