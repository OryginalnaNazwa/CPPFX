#include "../../include/CPPFX/mixins/padded.hpp"
#include "../../include/CPPFX/macros.hpp"
#include <stdexcept>  // for invalid_argument

using namespace CPPFX;

void Padded::SetPadding(float value) {
    if (value < 0.0f) {
        CPPFX_THROW(std::invalid_argument, "Negative padding.");
    }
    padding = value;
}

float Padded::GetPadding() const {
    return padding;
}
