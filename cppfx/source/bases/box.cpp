#include "../../include/CPPFX/bases/box.hpp"

using namespace CPPFX;

void Box::SetPadding(float value) {
    Padded::SetPadding(value);
    needsOrdering = true;
}

std::string Box::GetClassID() {
    return "Box";
}
