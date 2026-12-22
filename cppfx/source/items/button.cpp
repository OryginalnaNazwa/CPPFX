#include "../../include/CPPFX/items/button.hpp"
#include "../../include/CPPFX/macros.hpp"
#include "../../include/CPPFX/properties/alignment.hpp"
#include "../../include/CPPFX/mixins/numeric_value.hpp"
#include <stdexcept>  // for invalid_argument

using namespace CPPFX;

void Button::DrawMyself() const {
    if (IsFocused()) {
        DrawRectangleRec(::Rectangle{xAnchor, yAnchor, width, height}, pressedColour.GetColour()); //button during click
    } else DrawRectangleRec(::Rectangle{xAnchor, yAnchor, width, height}, colour.GetColour());

    if (!IsTextEmpty()) {
       DrawAlignedText(Alignment::CENTRE);
    }
    border.DrawMyself(xAnchor, yAnchor, width, height);
}

void Button::DoFocusAction(float dt) {
   timer += dt;
   if (timer > pressedTime) Defocus();
}

void Button::Defocus() {
    Item::Defocus();
    timer = 0.0f;
}

void Button::SetPressedTime(float time) {
    if (!NumericValue::IsValidValue(time) || time < 0.0f) {
        CPPFX_THROW(std::invalid_argument, "pressed time must be a non-negative finite number.");
    }
    pressedTime = time;
}

float Button::GetPressedTime() const {
    return pressedTime;
}

void Button::GetProperties(std::vector<Property*>& out) {
    TextItem::GetProperties(out);
    out.insert(out.end(), {&pressedColour});
}

std::string Button::GetClassID() {
    return "Button";
}

void EmbeddedButton::DoFocusAction(float dt) {
    if (IsFocused()) Button::DoFocusAction(dt);
}
