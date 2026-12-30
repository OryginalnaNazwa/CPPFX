#include "../../include/CPPFX/properties/border.hpp"
#include "../../include/CPPFX/macros.hpp"
#include <stdexcept>  // for invalid_argument

using namespace CPPFX;

void Border::SetThickness(float thickness) {
    if (thickness < 0.0f) {
        CPPFX_THROW_PROPERTY(std::invalid_argument, "Negative thickness.");
    } else {
        this->thickness = thickness;
    }
}

float Border::GetThickness() const {
    return thickness;
}

void Border::SetDrawingMethod(const std::function<void(const Border& border, float x, float y, float width, float height)>& drawMyself) {
    this->drawMyself = drawMyself;
}

void Border::RemoveDrawingMethod() {
    this->drawMyself = nullptr;
}

void Border::DrawMyself(float x, float y, float width, float height) const {
    if (thickness > 0.0f) {
        if (drawMyself) {
            drawMyself(*this, x, y, width, height);
        } else {
            DrawRectangleLinesEx({x - thickness, y - thickness, width + (2.0f * thickness), height + (2.0f * thickness)}, thickness, colour.GetColour());
        }
    }
}

void Border::GetProperties(std::vector<Property*>& out) {
    Property::GetProperties(out);
    out.push_back(&colour);
}

bool Border::operator==(const Border& other) const {
    return thickness == other.thickness && colour == other.colour && IsSameFunction(drawMyself, other.drawMyself);
}
