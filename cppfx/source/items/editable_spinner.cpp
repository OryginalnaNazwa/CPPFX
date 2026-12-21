#include "../../include/CPPFX/items/editable_spinner.hpp"

using namespace CPPFX;

void EditableSpinner::GetCallbacks(std::vector<Callback*>& out) {
    Spinner::GetCallbacks(out);
    out.insert(out.end(), {&editArea.onHover, &editArea.onDehover,
                           &editArea.onSubmit, &editArea.onInvalidInput});
}

void EditableSpinner::SyncEditArea() {
    editArea.numberFormat = numberFormat;
    editArea.upperBound = upperBound;
    editArea.lowerBound = lowerBound;
    editArea.upperBoundEnabled = upperBoundEnabled;
    editArea.lowerBoundEnabled = lowerBoundEnabled;
    editArea.border = showBorder;
    editArea.colour = colour;
    editArea.font = font;
    editArea.SetTextMargin(valueMargin);
}

void EditableSpinner::CommitEditArea() {
    if (!editArea.IsFocused()) return;
    editArea.Defocus();
    SetValue(editArea.GetValue()); // also shows the value again if the text was left empty
}

void EditableSpinner::SetValue(float value) {
    SyncEditArea();
    Spinner::SetValue(value);
    editArea.SetValue(this->value);
}

void EditableSpinner::DrawMyself() const {
    editArea.DrawMyself();
    incrementButton.DrawMyself();
    decrementButton.DrawMyself();

    border.DrawMyself(xAnchor - showBorder.GetThickness(), yAnchor - showBorder.GetThickness(), width + (2.0f * showBorder.GetThickness()), height + (2.0f * showBorder.GetThickness()));
}

void EditableSpinner::DoPassiveAction(float dt) {
    Spinner::DoPassiveAction(dt);
    if (editArea.numberFormat != numberFormat && !editArea.IsFocused()) SetValue(value);
    SyncEditArea();
}

void EditableSpinner::DoFocusAction(float dt, Vector2 mousePosition) {
    if (incrementButton.WasIClicked(mousePosition)) {
        CommitEditArea();
        incrementButton.Focus();
        incrementButton.onClick.Arm();
    } else if (decrementButton.WasIClicked(mousePosition)) {
        CommitEditArea();
        decrementButton.Focus();
        decrementButton.onClick.Arm();
    } else if (editArea.WasIClicked(mousePosition)) {
        editArea.Focus();
    } else {
        CommitEditArea();
    }
    DoFocusAction(dt);
}

void EditableSpinner::DoFocusAction(float dt) {
    incrementButton.DoFocusAction(dt);
    decrementButton.DoFocusAction(dt);
    const bool wasEditing = editArea.IsFocused();
    editArea.DoFocusAction(dt);
    if (wasEditing && !editArea.IsFocused()) SetValue(editArea.GetValue()); // submitted
}

void EditableSpinner::SetX(float x) {
    Spinner::SetX(x);
    editArea.SetX(xAnchor);
}

void EditableSpinner::SetY(float y) {
    Spinner::SetY(y);
    editArea.SetY(yAnchor);
}

void EditableSpinner::SetWidth(float value) {
    Spinner::SetWidth(value);
    editArea.SetWidth(width - incrementButton.GetWidth());
}

void EditableSpinner::SetHeight(float value) {
    Spinner::SetHeight(value);
    editArea.SetHeight(height);
}

void EditableSpinner::SetValueMargin(float value) {
    Spinner::SetValueMargin(value);
    editArea.SetTextMargin(value);
}

void EditableSpinner::Defocus() {
    CommitEditArea();
    Spinner::Defocus();
}

void EditableSpinner::SetToWorld() {
    editArea.SetToWorld();
    Spinner::SetToWorld();
}

void EditableSpinner::SetToScreen() {
    editArea.SetToScreen();
    Spinner::SetToScreen();
}

std::string EditableSpinner::GetClassID() {
    return "EditableSpinner";
}

void EditableSpinner::GetParts(std::vector<Item*>& out) {
    Spinner::GetParts(out);
    out.insert(out.end(), {&editArea});
}
