#include "../../include/CPPFX/items/pressed_button.hpp"
#include "../../include/CPPFX/properties/alignment.hpp"

using namespace CPPFX;

void PressedButton::DrawMyself() const {
    std::string textToDisplay;
    if (IsPressed()) {
        DrawRectangleRec(::Rectangle{xAnchor, yAnchor, width, height}, PersistentState::pressedColour.GetColour());
        textToDisplay = pressedText;
    } else {
        DrawRectangleRec(::Rectangle{xAnchor, yAnchor, width, height}, colour.GetColour());
        textToDisplay = GetText();
    }

    if (textToDisplay != "") {
       DrawAlignedText(Alignment::CENTRE, textToDisplay, font);
    }
    border.DrawMyself(xAnchor, yAnchor, width, height);
}

void PressedButton::DoFocusAction(float /*dt*/) {
    return;
}

void PressedButton::DoFocusAction(float /*dt*/, Vector2 /*mousePosition*/) {
    SwitchPress();
}

void PressedButton::SetPressedText(const std::string& value) {
    pressedText = value;
}

void PressedButton::ClearPressedText() {
    pressedText = "";
}

const std::string& PressedButton::GetPressedText() const {
    return pressedText;
}

void PressedButton::GetProperties(std::vector<Property*>& out) {
    TextItem::GetProperties(out);
    out.insert(out.end(), {&pressedColour});
}

std::string PressedButton::GetClassID() {
    return "PressedButton";
}
