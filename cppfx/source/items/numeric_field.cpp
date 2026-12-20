#include "../../include/CPPFX/items/numeric_field.hpp"
#include "../../include/CPPFX/macros.hpp"
#include "../../include/CPPFX/mixins/numeric_value.hpp"
#include <optional>  // for optional

using namespace CPPFX;

void NumericField::DoFocusAction(float dt) {
    const bool wasArmed = onChange.IsArmed();
    const float oldValue = GetValue();
    TextField::DoFocusAction(dt);
    if (!wasArmed && GetValue() == oldValue) onChange.Disarm();
}

void NumericField::Defocus() {
    TextField::Defocus();
    if (IsTextEmpty()) return;

    const std::optional<float> parsed = StringToFloat(GetText());
    if (!parsed) onInvalidInput.Arm();

    SetValue(parsed.value_or(GetValue()));
}

void NumericField::GetCallbacks(std::vector<Callback*>& out) {
    TextField::GetCallbacks(out);
    out.push_back(&onInvalidInput);
}

void NumericField::SetValue(float value) {
    const bool wasArmed = onChange.IsArmed();
    const float oldValue = GetValue();

    NumericValue::SetValue(numberFormat.Round(ClampValue(value)));
    TextField::SetText(numberFormat.Format(this->value));

    if (!wasArmed && GetValue() == oldValue) onChange.Disarm();
}

void NumericField::SetText(const std::string& text) {
    const std::optional<float> parsed = StringToFloat(text);
    if (!parsed) CPPFX_WARN("In " + GetFxID() + " " + GetID() + ": invalid text set. Keeping the previous value.");

    SetValue(parsed.value_or(GetValue()));
}

std::string NumericField::GetClassID() {
    return "NumericField";
}

void EmbeddedNumericField::DoFocusAction(float dt) {
    if (IsFocused()) NumericField::DoFocusAction(dt);
}

void NumericField::GetProperties(std::vector<Property*>& out) {
    TextField::GetProperties(out);
    out.insert(out.end(), {&numberFormat});
}
