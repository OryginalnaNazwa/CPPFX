#include "../../include/CPPFX/items/radio_group.hpp"
#include "../../include/CPPFX/macros.hpp"
#include <algorithm>  // for max
#include <limits>     // for numeric_limits
#include <stdexcept>  // for invalid_argument, runtime_error, out_of_range
#include <utility>    // for move

using namespace CPPFX;

void RadioGroup::DrawMyself() const {
    DrawRectangleRec(::Rectangle{xAnchor, yAnchor, width, height}, colour.GetColour());
    border.DrawMyself(xAnchor, yAnchor, width, height);
    for (const auto& button : buttonsInDrawingOrder) {
        button->DrawMyself();
    }
}

void RadioGroup::DoPassiveAction(float /*dt*/) {
    if (needsOrdering) {
        SetButtonsPositions();
    }
}

void RadioGroup::DoHoverAction(float /*dt*/, const Vector2 mousePosition) {
    for (auto& button : buttonsInDrawingOrder) {
        if (button->WasIClicked(mousePosition)) button->Hover();
        else button->Dehover();
    }
}

void RadioGroup::DoFocusAction(float /*dt*/) {
    return;
}

void RadioGroup::DoFocusAction(float /*dt*/, Vector2 mousePosition) {
    for (auto& [key, button] : buttons) {
        if (button->WasIClicked(mousePosition)) {
            if (!button->IsPressed()) onChange.Arm();
            UnpressButtons();
            button->Press();
            return;
        }
    }
}

void RadioGroup::Dehover() {
    Item::Dehover();
    for (auto& button : buttonsInDrawingOrder) button->Dehover();
}

void RadioGroup::AddButton(const std::string& label) {
    if (label == "") {
        CPPFX_WARN("If for some reason you want no label, use ' '/ spaces.");
        CPPFX_THROW(std::invalid_argument, "Cannot add button - empty label.");
    }
    if (IsLabelTaken(label)) {
        CPPFX_THROW(std::invalid_argument, "Cannot add button - label " + label + " already taken.");
    }

    std::unique_ptr<EmbeddedRadioButton> button(new EmbeddedRadioButton(this, label)); // constructor is protected
    button->SetText(label);
    button->hoveredColour.BlendTo(GREY, 0.25f);
    button->SetHoverCallbacksToSwap();
    if (buttons.empty()) button->Press();
    buttonsInDrawingOrder.push_back(button.get());
    buttons.insert({label, std::move(button)});
    needsOrdering = true;
    callbackCacheDirty = true;
}

void RadioGroup::RemoveButton(const std::string& label) {
    if (buttons.empty()) {
        CPPFX_THROW(std::runtime_error, "Cannot remove button because there's none.");
    }
    if (!IsLabelTaken(label)) {
        CPPFX_THROW(std::out_of_range, "No button with label " + label + " found - cannot remove it.");
    }
    EmbeddedRadioButton* removed = buttons.at(label).get();
    const bool wasPressed = removed->IsPressed();
    std::erase(buttonsInDrawingOrder, removed);
    buttons.erase(label);
    if (wasPressed && !buttonsInDrawingOrder.empty()) buttonsInDrawingOrder.front()->Press();
    needsOrdering = true;
    callbackCacheDirty = true;
}

void RadioGroup::ChangeButtonLabel(const std::string& oldLabel, const std::string& newLabel) {
    if (buttons.empty()) CPPFX_THROW(std::runtime_error, "Cannot change labels on no buttons.");
    if (!IsLabelTaken(oldLabel)) CPPFX_THROW(std::out_of_range, "No button with label " + oldLabel + " found - cannot change it.");
    if (oldLabel == newLabel) return;
    if (newLabel == "") {
        CPPFX_WARN("If for some reason you want no label, use ' '/ spaces.");
        CPPFX_THROW(std::invalid_argument, "Cannot change label to an empty one.");
    }
    if (IsLabelTaken(newLabel)) CPPFX_THROW(std::invalid_argument, "Label " + newLabel + " already exists - cannot change another button to it.");

    auto node = buttons.extract(oldLabel);
    node.key() = newLabel;
    node.mapped()->SetText(newLabel);
    node.mapped()->ID = newLabel;
    buttons.insert(std::move(node));
    needsOrdering = true;
}

bool RadioGroup::IsLabelTaken(const std::string& label) const {
    return buttons.contains(label);
}

void RadioGroup::PressButton(const std::string& label) {
    if (buttons.empty()) {
        CPPFX_THROW(std::runtime_error, "Cannot press a button because there's none.");
    }
    if (!IsLabelTaken(label)) {
        CPPFX_THROW(std::out_of_range, "No button with label " + label + " found - cannot press.");
    }

    UnpressButtons();
    buttons.at(label)->Press();
}

bool RadioGroup::IsButtonPressed(const std::string& label) const {
    if (buttons.empty()) {
        CPPFX_THROW(std::runtime_error, "Cannot check whether a button is pressed because there's none.");
    }
    if (!IsLabelTaken(label)) {
        CPPFX_THROW(std::out_of_range, "No button with label " + label + " found - cannot check whether it's pressed.");
    }

    return buttons.at(label)->IsPressed();
}

std::string RadioGroup::WhichButtonIsCurrentlyPressed() const {
    for (const auto& [key, button] : buttons) {
        if (button->IsPressed()) return key;
    }
    CPPFX_THROW(std::runtime_error, "No pressed buttons found. Either there are no buttons or something went deeply wrong.");
}

std::string RadioGroup::GetHoveredButton() const {
    if (buttons.empty()) CPPFX_THROW(std::runtime_error, "No button can be hovered as there's none.");
    for (const auto& [key, button] : buttons) {
        if (button->IsHovered()) return key;
    }
    return "";
}

void RadioGroup::SetButtonsBackgroundColour(const Color& colour) {
    if (buttons.empty()) CPPFX_THROW(std::runtime_error, "Cannot change background colour on no buttons.");
    for (auto& [key, button] : buttons) {
        button->colour.SetColour(colour);
    }
}

void RadioGroup::SetButtonsPressedColour(const Color& colour) {
    if (buttons.empty()) CPPFX_THROW(std::runtime_error, "Cannot change pressed colour on no buttons.");
    for (auto& [key, button] : buttons) {
        button->pressedColour.SetColour(colour);
    }
}

void RadioGroup::SetButtonColours(const Color& backgroundColour, const Color& pressedColour) {
    SetButtonsBackgroundColour(backgroundColour);
    SetButtonsPressedColour(pressedColour);
}

void RadioGroup::SetButtonsHoverColour(const Color& colour) {
    if (buttons.empty()) CPPFX_THROW(std::runtime_error, "Cannot change hover colour on no buttons.");
    for (auto& [key, button] : buttons) {
        // while hovered with the swap on, the hover colour currently sits in colour
        if (button->IsHovered() && button->onHover.IsSet()) button->colour.SetColour(colour);
        else button->hoveredColour.SetColour(colour);
    }
}

void RadioGroup::EnableButtonsHover() {
    if (buttons.empty()) CPPFX_THROW(std::runtime_error, "Cannot enable hover on no buttons.");
    for (auto& [key, button] : buttons) {
        if (!button->onHover.IsSet()) button->SetHoverCallbacksToSwap();
    }
}

void RadioGroup::DisableButtonsHover() {
    if (buttons.empty()) CPPFX_THROW(std::runtime_error, "Cannot disable hover on no buttons.");
    for (auto& [key, button] : buttons) {
        if (!button->onHover.IsSet()) continue;
        if (button->IsHovered()) button->SwapHoverColour();
        button->onHover.Clear();
        button->onDehover.Clear();
    }
}

void RadioGroup::SetButtonsFont(::Font font) {
    if (buttons.empty()) CPPFX_THROW(std::runtime_error, "Cannot change font on no buttons.");
    for (auto& [key, button] : buttons) {
        button->font.SetFont(font);   // keeps each button's size/colour, swaps the atlas
    }
    needsOrdering = true;             // total width/height depend on the font
}

void RadioGroup::SetButtonsFont(const CPPFX::Font& font) {
    if (buttons.empty()) CPPFX_THROW(std::runtime_error, "Cannot change font on no buttons.");
    for (auto& [key, button] : buttons) {
        button->font = font;          // shares the atlas, also copies size, spacing and colour
    }
    needsOrdering = true;
}

void RadioGroup::SetButtonAlignment(Alignment::Alignments alignment) {
    if (buttons.empty()) CPPFX_THROW(std::runtime_error, "Cannot change alignment on no buttons.");
    for (auto& [key, button] : buttons) {
        button->alignment.SetAlignment(alignment);
    }
    needsOrdering = true;
}

void RadioGroup::SetLabelMargins(float margin) {
    if (margin  < 0.0f) CPPFX_THROW(std::invalid_argument, "Cannot set buttons label margin to a negative value.");
    if (buttons.empty()) CPPFX_THROW(std::runtime_error, "Cannot set buttons label margin because there's no buttons");

    for (auto& [key, button] : buttons) {
        button->SetLabelMargin(margin);
    }
    needsOrdering = true;
}

void RadioGroup::SetTextMargins(float margin) {
    if (margin  < 0.0f) CPPFX_THROW(std::invalid_argument, "Cannot set buttons text margin to a negative value.");
    if (buttons.empty()) CPPFX_THROW(std::runtime_error, "Cannot set buttons text margin because there's no buttons");

    for (auto& [key, button] : buttons) {
        button->SetTextMargin(margin);
    }
    needsOrdering = true;
}

void RadioGroup::SetButtonMargin(float distance) {
    if (distance < 0.0f) CPPFX_THROW(std::invalid_argument, "Cannot set button margin to a negative value.");
    buttonMargin = distance;
}

float RadioGroup::GetButtonMargin() const {
    return buttonMargin;
}

void RadioGroup::SetToVertical() {
    vertical = true;
    needsOrdering = true;
}

void RadioGroup::SetToHorizontal() {
    vertical = false;
    needsOrdering = true;
}

void RadioGroup::SetVerticality(bool flag) {
    vertical = flag;
    needsOrdering = true;
}

bool RadioGroup::IsVertical() const {
    return vertical;
}

void RadioGroup::SetGroupsNumber(int number) {
    if (number < 1) CPPFX_THROW(std::invalid_argument, "There's no way to have less than 1 group.");
    groups = (size_t)(number);
    needsOrdering = true;
}

void RadioGroup::SetColumnsNumber(int number) {
    try {
        SetGroupsNumber(number);
    } catch (const std::invalid_argument&) {
        CPPFX_THROW(std::invalid_argument, "There's no way to have less than 1 column.");
    }
}

void RadioGroup::SetRowsNumber(int number) {
    try {
        SetGroupsNumber(number);
    } catch (const std::invalid_argument&) {
        CPPFX_THROW(std::invalid_argument, "There's no way to have less than 1 row.");
    }
}

size_t RadioGroup::GetGroupsNumber() const {
    return groups;
}

size_t RadioGroup::GetColumnsNumber() const {
    return GetGroupsNumber();
}

size_t RadioGroup::GetRowsNumber() const {
    return GetGroupsNumber();
}

void RadioGroup::SetX(float x) {
    Item::SetX(x);
    needsOrdering = true;
}

void RadioGroup::SetY(float y) {
    Item::SetY(y);
    needsOrdering = true;
}

void RadioGroup::SetButtonsPositions() {
    if (buttonsInDrawingOrder.empty()) return;

    size_t perGroup = buttons.size() / groups;
    size_t remainder = buttons.size() % groups;

    if (vertical) {
        std::vector<float> columnWidths(groups, 0.0f);
        size_t currentGroup = 0, currentButton = 1;
        for (const auto& button : buttonsInDrawingOrder) {
            columnWidths[currentGroup] = std::max(columnWidths[currentGroup], button->GetTotalWidth());
            size_t thisColumnSize = (currentGroup < remainder) ? perGroup + 1 : perGroup;
            if (currentButton == thisColumnSize) {
                currentButton = 1;
                currentGroup++;
            } else currentButton++;
        }

        std::vector<float> columnX(groups, 0.0f);
        columnX[0] = xAnchor + buttonMargin;
        for (size_t c = 1; c < groups; c++) {
            columnX[c] = columnX[c-1] + columnWidths[c-1] + padding + buttonMargin;
        }

        currentGroup = 0; currentButton = 1;
        float currentY = yAnchor + buttonMargin;
        for (const auto& button : buttonsInDrawingOrder) {
            button->SetX(columnX[currentGroup]);
            button->SetY(currentY);
            currentY += button->GetTotalHeight() + padding;
            size_t thisColumnSize = (currentGroup < remainder) ? perGroup + 1 : perGroup;
            if (currentButton == thisColumnSize) {
                currentButton = 1;
                currentGroup++;
                currentY = yAnchor + buttonMargin;
            } else currentButton++;
        }

    } else {
        std::vector<float> rowHeights(groups, 0.0f);
        size_t currentGroup = 0, currentButton = 1;
        for (const auto& button : buttonsInDrawingOrder) {
            rowHeights[currentGroup] = std::max(rowHeights[currentGroup], button->GetTotalHeight());
            size_t thisRowSize = (currentGroup < remainder) ? perGroup + 1 : perGroup;
            if (currentButton == thisRowSize) {
                currentButton = 1;
                currentGroup++;
            } else currentButton++;
        }

        std::vector<float> rowY(groups, 0.0f);
        rowY[0] = yAnchor + buttonMargin;
        for (size_t r = 1; r < groups; r++) {
            rowY[r] = rowY[r-1] + rowHeights[r-1] + padding + buttonMargin;
        }

        currentGroup = 0; currentButton = 1;
        float currentX = xAnchor + buttonMargin;
        for (const auto& button : buttonsInDrawingOrder) {
            button->SetX(currentX);
            button->SetY(rowY[currentGroup]);
            currentX += button->GetTotalWidth() + padding;
            size_t thisRowSize = (currentGroup < remainder) ? perGroup + 1 : perGroup;
            if (currentButton == thisRowSize) {
                currentButton = 1;
                currentGroup++;
                currentX = xAnchor + buttonMargin;
            } else currentButton++;
        }
    }

    ExpandToButtons();
    needsOrdering = false;
}

void RadioGroup::ExpandToButtons() {
    if (buttons.empty()) CPPFX_THROW(std::runtime_error, "No buttons to expand to.");

    float maxX = std::numeric_limits<float>::lowest(), maxY = std::numeric_limits<float>::lowest();
    for (const auto& [key, button] : buttons) {
        if (button->GetX() + button->GetTotalWidth() > maxX) maxX = button->GetX() + button->GetTotalWidth();
        if (button->GetY() + button->GetTotalHeight() > maxY) maxY = button->GetY() + button->GetTotalHeight();
    }
    if (maxX > xAnchor + width) SetWidth(maxX - xAnchor + buttonMargin);
    if (maxY > yAnchor + height) SetHeight(maxY - yAnchor + buttonMargin);
}

void RadioGroup::FitToButtons() {
    if (buttons.empty()) CPPFX_THROW(std::runtime_error, "No buttons to fit to.");

    float maxX = std::numeric_limits<float>::lowest(), maxY = std::numeric_limits<float>::lowest();
    for (const auto& [key, button] : buttons) {
        if (button->GetX() + button->GetTotalWidth() > maxX) maxX = button->GetX() + button->GetTotalWidth();
        if (button->GetY() + button->GetTotalHeight() > maxY) maxY = button->GetY() + button->GetTotalHeight();
    }
    SetWidth(maxX - xAnchor + buttonMargin);
    SetHeight(maxY - yAnchor + buttonMargin);
}

void RadioGroup::GetCallbacks(std::vector<Callback*>& out) {
    // buttons first: the group's own callbacks may remove buttons, so they must run last
    for (auto& button : buttonsInDrawingOrder) {
        out.insert(out.end(), {&button->onHover, &button->onDehover});
    }
    Item::GetCallbacks(out);
}

void RadioGroup::GetParts(std::vector<Item*>& out) {
    Item::GetParts(out);
    out.insert(out.end(), buttonsInDrawingOrder.begin(), buttonsInDrawingOrder.end());
}

std::string RadioGroup::GetClassID() {
    return "RadioGroup";
}

void RadioGroup::UnpressButtons() {
    if (buttons.empty()) CPPFX_THROW(std::runtime_error, "Cannot unpress nonexistent buttons.");
    for (auto& [key, button] : buttons) {
        button->Unpress();
    }
}
