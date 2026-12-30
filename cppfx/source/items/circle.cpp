#include "../../include/CPPFX/items/circle.hpp"
#include <raylib.h>

using namespace CPPFX;

void CPPFX::Circle::DrawMyself() const {
    border.DrawMyself(TranslateXToCorner(), TranslateYToCorner(), width, width);
    DrawCircleV(TranslateXYToCentre(), GetRadius(), colour.GetColour());
}

float CPPFX::Circle::CalculateMyArea() const {
    return PI * GetRadius() * GetRadius();
}

std::string Circle::GetClassID() {
    return "Circle";
}
