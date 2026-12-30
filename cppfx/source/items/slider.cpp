#include "../../include/CPPFX/items/slider.hpp"
#include "../../include/CPPFX/macros.hpp"
#include <algorithm> // for max, min
#include <stdexcept>

using namespace CPPFX;

void Slider::DoHoverAction(float /*dt*/, const Vector2 mousePosition) {
    if (!followsHover) return;
    if (focused && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) return; // dragging moves it already
    SetFromOffset(mousePosition.x - xAnchor);
}

void Slider::DoFocusAction(float /*dt*/) {
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        SetFromOffset((width * GetFraction()) + GetMouseDelta().x);
    }
}

void Slider::DoFocusAction(float /*dt*/, Vector2 mousePosition) {
    SetFromOffset(mousePosition.x - xAnchor);
}

void Slider::DrawMyself() const {
    DrawRectangleRec(::Rectangle{xAnchor, yAnchor + (height * (1.0f - barThickness) * 0.5f), width, barThickness * height}, barColour.GetColour());
    const Vector2 handleCentre = Vector2{xAnchor + (width * GetFraction()), yAnchor + (height * 0.5f)};
    DrawCircleV(handleCentre, handleRadius, colour.GetColour());
    DrawCircleV(handleCentre, smallerCircleRadius, smallerCircleColour.GetColour());
    border.DrawMyself(xAnchor - handleRadius, std::min(yAnchor, yAnchor + (height * 0.5f) - handleRadius), width + (2.0f * handleRadius), std::max(height, 2.0f * handleRadius));
}

bool Slider::WasIClicked(Vector2 mousePosition) const {
    const float top = std::min(yAnchor, yAnchor + (height * 0.5f) - handleRadius);
    const float bottom = top + std::max(height, 2.0f * handleRadius);
    return mousePosition.x >= xAnchor - handleRadius && mousePosition.x <= xAnchor + width + handleRadius
        && mousePosition.y >= top && mousePosition.y <= bottom;
}

void Slider::SetFraction(float fraction) {
    SetValue(lowerBound + (fraction * (upperBound - lowerBound)));
}

float Slider::GetFraction() const {
    const float range = upperBound - lowerBound;
    if (range <= 0.0f) return 0.0f;
    return ClampTo((value - lowerBound) / range, 0.0f, 1.0f);
}

float Slider::GetTotalHeight() const {
    return std::max(Item::GetTotalHeight(), (2.0f * handleRadius) + (border.GetThickness() * 2.0f));
}

float Slider::GetTotalWidth() const {
    return Item::GetTotalWidth() + (2.0f * handleRadius);
}

void Slider::SetBarThickness(float factorOfHeight) {
    if (!(factorOfHeight >= 0.0f && factorOfHeight <= 1.0f)) {
        CPPFX_THROW(std::invalid_argument, "Bar thickness outside [0, 1] - cannot set it.");
    }
    barThickness = factorOfHeight;
}

float Slider::GetBarThickness() const {
    return barThickness;
}

void Slider::SetHandleRadius(float radius) {
    if (!(radius >= 0.0f)) {
        CPPFX_THROW(std::invalid_argument, "Handle radius must be non-negative - cannot set it.");
    }
    if (smallerCircleRadius > 0.0f && radius <= smallerCircleRadius) CPPFX_WARN("In " + fxID + " " + ID + ": smaller radius covers the handle.");
    handleRadius = radius;
}

float Slider::GetHandleRadius() const {
    return handleRadius;
}

void Slider::SetSmallerCircleRadius(float radius) {
    if (!(radius >= 0.0f)) {
        CPPFX_THROW(std::invalid_argument, "Smaller circle radius must be non-negative - cannot set it.");
    }
    if (radius > 0.0f && radius >= handleRadius) CPPFX_WARN("In " + fxID + " " + ID + ": smaller radius covers the handle.");
    smallerCircleRadius = radius;
}

float Slider::GetSmallerCircleRadius() const {
    return smallerCircleRadius;
}

void Slider::DoFollowHover() {
    followsHover = true;
}

void Slider::DoNotFollowHover() {
    followsHover = false;
}

void Slider::SetFollowingHover(bool flag) {
    followsHover = flag;
}

bool Slider::IsFollowingHover() const {
    return followsHover;
}

void Slider::GetProperties(std::vector<Property*>& out) {
    Item::GetProperties(out);
    out.insert(out.end(), {&numberFormat, &barColour, &smallerCircleColour});
}

std::string Slider::GetClassID() {
    return "Slider";
}

void Slider::SetFromOffset(float offset) {
    if (width == 0.0f) {
        return;
    }
    SetFraction(offset / width);
}
