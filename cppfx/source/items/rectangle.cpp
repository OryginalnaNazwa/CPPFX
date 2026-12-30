#include "../../include/CPPFX/items/rectangle.hpp"
#include <raylib.h>

using namespace CPPFX;

void CPPFX::Rectangle::DrawMyself() const {
    DrawRectangleRec(::Rectangle{xAnchor, yAnchor, width, height}, colour.GetColour());
    border.DrawMyself(xAnchor, yAnchor, width, height);
}

float CPPFX::Rectangle::CalculateMyArea() const {
    return width * height;
}

std::string CPPFX::Rectangle::GetClassID() {
    return "Rectangle";
}
