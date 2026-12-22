#include "../../include/CPPFX/items/square.hpp"
#include <raylib.h>

using namespace CPPFX;

void CPPFX::Square::DrawMyself() const {
    DrawRectangleRec(::Rectangle{xAnchor, yAnchor, width, width}, colour.GetColour());
    border.DrawMyself(xAnchor, yAnchor, width, width);
}

float CPPFX::Square::CalculateMyArea() const {
    return width * width;
}

void CPPFX::Square::SetWidth(float value) {
    Item::SetWidth(value);
    height = width;
}

void CPPFX::Square::SetHeight(float value) {
    SetWidth(value);
}

float CPPFX::Square::GetHeight() const {
    return Item::GetWidth();
}

float CPPFX::Square::GetTotalHeight() const {
    return Item::GetTotalWidth();
}

std::string CPPFX::Square::GetClassID() {
    return "Square";
}
