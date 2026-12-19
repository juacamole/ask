#include "allam.hpp"
#include "term.hpp"

using namespace ask;

int main() {
    std::string model = pick_model();
    if (model.empty()) return 1;
    out(color::dim, "model: ", color::reset, color::bold, model, color::reset, "\n");
}
