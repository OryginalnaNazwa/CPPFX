#include "../../include/CPPFX/items/combo_box.hpp"
#include "../../include/CPPFX/bases/text_item.hpp"
#include <stdexcept>  // for invalid_argument

using namespace CPPFX;

void ComboBox::DrawMyself() const {
    if (focused) {
        addArea.DrawMyself();
        DrawList();
    } else {
        DrawHeader();
    }
    DrawFrame();
}

void ComboBox::CommitAddArea() {
    std::string label = addArea.GetText();
    if (label.empty()) return;
    if (!IsLabelTaken(label)) {
        try {
            AddItem(label);
        } catch (const std::invalid_argument&) {
            addArea.ClearText();
            return;
        }
    }
    SetCurrent(label);
    onCommit.Arm();
    if (expandsToTextAutomatically) ExpandToText();
    Defocus();
}

void ComboBox::DoFocusAction(float dt) {
    justOpened = false;
    if (!addArea.IsFocused()) return;
    if (IsKeyPressed(KEY_ENTER)) CommitAddArea();
    else addArea.DoFocusAction(dt);
}

void ComboBox::DoFocusAction(float dt, Vector2 mousePosition) {
    if (justOpened) {
        justOpened = false;
        return;
    }
    if (!WasIClicked(mousePosition)) {
        Defocus();
        return;
    }
    if (mousePosition.y < GetListTop()) {   // the header slot - addArea lives there while open
        if (addArea.WasIClicked(mousePosition)) addArea.Focus();
        DoFocusAction(dt);
        return;
    }
    const int index = GetIndexAt(mousePosition.y);
    if (index >= 0) {
        const std::string label = valuesInOrder[index];
        SetCurrent(label);
        Defocus();
    } else if (values.empty()) {
        Defocus();
    }
}

void ComboBox::GetCallbacks(std::vector<Callback*>& out) {
    DropDown<std::string>::GetCallbacks(out);
    out.push_back(&onCommit);
}

void ComboBox::SetX(float x) {
    DropDown<std::string>::SetX(x);
    addArea.SetX(xAnchor);
}

void ComboBox::SetY(float y) {
    DropDown<std::string>::SetY(y);
    addArea.SetY(yAnchor);
}

void ComboBox::SetWidth(float value) {
    DropDown<std::string>::SetWidth(value);
    addArea.SetWidth(width);
}

void ComboBox::SetHeight(float value) {
    DropDown<std::string>::SetHeight(value);
    addArea.SetHeight(height);
}

void ComboBox::SetToWorld() {
    DropDown<std::string>::SetToWorld();
    addArea.SetToWorld();
}

void ComboBox::SetToScreen() {
    DropDown<std::string>::SetToScreen();
    addArea.SetToScreen();
}

void ComboBox::MakeVisible() {
    DropDown<std::string>::MakeVisible();
    addArea.MakeVisible();
}

void ComboBox::MakeInvisible() {
    DropDown<std::string>::MakeInvisible();
    addArea.MakeInvisible();
}

void ComboBox::SetVisible(bool flag) {
    DropDown<std::string>::SetVisible(flag);
    addArea.SetVisible(flag);
}

void ComboBox::MakeActive() {
    DropDown<std::string>::MakeActive();
    addArea.MakeActive();
}

void ComboBox::MakeInactive() {
    DropDown<std::string>::MakeInactive();
    addArea.MakeInactive();
}

void ComboBox::SetInactive(bool flag) {
    DropDown<std::string>::SetInactive(flag);
    addArea.SetInactive(flag);
}

void ComboBox::Focus() {
    if (opensOnSecondClick) justOpened = true;
    DropDown<std::string>::Focus();
    addArea.Show();
}

void ComboBox::Defocus() {
    addArea.ClearText();
    addArea.Defocus();
    addArea.Hide();
    DropDown<std::string>::Defocus();
}

void ComboBox::SetTextMargin(float margin) {
    TextItem::SetTextMargin(margin);
    addArea.SetTextMargin(margin);
}

void ComboBox::ImmediatelyFocusAddArea() {
    opensOnSecondClick = false;
}

void ComboBox::AddAreaFocusesOnSecondClick() {
    opensOnSecondClick = true;
}

void ComboBox::AddAreaShouldFocusOnSecondClick(bool should) {
    opensOnSecondClick = should;
}

bool ComboBox::DoesAddAreaFocusOnSecondClick() const {
    return opensOnSecondClick;
}

std::string ComboBox::GetClassID() {
    return "ComboBox";
}

void ComboBox::GetParts(std::vector<Item*>& out) {
    DropDown<std::string>::GetParts(out);
    out.insert(out.end(), {&addArea});
}
