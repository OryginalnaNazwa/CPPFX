#include "../../include/CPPFX/items/slider.hpp"
#include "../../include/CPPFX/mixins/numeric_bounds.hpp"
#include "../../include/CPPFX/macros.hpp"
#include <algorithm>
#include <stdexcept>

using namespace CPPFX;

void Slider::DoFocusAction(float /*dt*/) {
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        GuardedSet((width * value) + GetMouseDelta().x);
    }
}
void Slider::DoFocusAction(float /*dt*/, Vector2 mousePosition) {
    if (WasIClicked(mousePosition)) {
        GuardedSet(mousePosition.x - xAnchor);
    }
}

void Slider::DrawMyself() const {
    DrawRectangleRec(::Rectangle{xAnchor, yAnchor + (height * (1.0f - barWidthFactor) * 0.5f), width, barWidthFactor * height}, barColour.GetColour());
    DrawCircleV(Vector2{xAnchor + (width * value), yAnchor + (height * 0.5f)}, handleRadius, colour.GetColour());
    DrawCircleV(Vector2{xAnchor + (width * value), yAnchor + (height * 0.5f)}, smallerCircleRadius, smallerCircleColour.GetColour());
    border.DrawMyself(xAnchor - handleRadius, std::min(yAnchor, yAnchor + (height * 0.5f) - handleRadius), width + (2.0f * handleRadius), std::max(height, 2.0f * handleRadius));
}

bool Slider::WasIClicked(Vector2 mousePosition) const {
    const float top = std::min(yAnchor, yAnchor + (height * 0.5f) - handleRadius);
    const float bottom = top + std::max(height, 2.0f * handleRadius);
    return mousePosition.x >= xAnchor - handleRadius && mousePosition.x <= xAnchor + width + handleRadius
        && mousePosition.y >= top && mousePosition.y <= bottom;
}

float Slider::GetTotalHeight() const {
    return std::max(Item::GetTotalHeight(), (2.0f * handleRadius) + (border.GetThickness() * 2.0f));
}

float Slider::GetTotalWidth() const {
    return Item::GetTotalWidth() + (2.0f * handleRadius);
}

void Slider::SetValue(float value) {
    NumericValue::SetValue(NumericBounds::ClampTo(value, 0.0f, 1.0f));
}

void Slider::GuardedSet(float numerator) {
    if (width == 0.0f) {
        value = 0.0f;
        return;
    }
    SetValue(numerator / width);
}

void Slider::SetBarThickness(float factorOfHeight) {
    if (!(factorOfHeight > 0.0f && factorOfHeight <= 1.0f)) {
        CPPFX_THROW(std::invalid_argument, "Bar thickness outside (0, 1] - cannot set it.");
    }
    barWidthFactor = factorOfHeight;
}

float Slider::GetBarThickness() const {
    return barWidthFactor;
}

void Slider::SetHandleRadius(float radius) {
    if (!(radius >= 0.0f)) {
        CPPFX_THROW(std::invalid_argument, "Handle radius must be non-negative - cannot set it.");
    }
    if (radius <= smallerCircleRadius) CPPFX_WARN("In " + fxID + " " + ID + ": smaller radius covers the handle.");
    handleRadius = radius;
}

float Slider::GetHandleRadius() const {
    return handleRadius;
}

void Slider::SetSmallerCircleRadius(float radius) {
    if (!(radius >= 0.0f)) {
        CPPFX_THROW(std::invalid_argument, "Smaller circle radius must be non-negative - cannot set it.");
    }
    if (radius >= handleRadius) CPPFX_WARN("In " + fxID + " " + ID + ": smaller radius covers the handle.");
    smallerCircleRadius = radius;
}

float Slider::GetSmallerCircleRadius() const {
    return smallerCircleRadius;
}

std::string Slider::GetClassID() {
    return "Slider";
}
