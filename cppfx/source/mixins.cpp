#include "../include/CPPFX/mixins.hpp"
#include <stdexcept>  // for invalid_argument
#include <string>     // for operator+, allocator, char_traits, basic_string
#include <cmath>
#include <limits>     // for numeric_limits
#include <optional>
#include <numeric>
#include <charconv>
#include <algorithm>

using namespace CPPFX;

// --- Circular ---

bool Circular::WasIClicked(Vector2 mousePosition) const {
    if (CheckCollisionPointCircle(mousePosition, {TranslateXToCentre(), TranslateYToCentre()}, GetRadius())) return true;
    return false;
}

void Circular::MakeCentreBased() {
    xyIsCentre = true;
}

void Circular::MakeTopLeftBased() {
    xyIsCentre = false;
}

void Circular::SetCoordinatesBase(bool flag) {
    xyIsCentre = flag;
}

bool Circular::IsAnchoredAtCentre() const {
    return xyIsCentre;
}

float Circular::TranslateXToCentre() const {
    if (xyIsCentre) {
        return xAnchor;
    } else {
        return xAnchor + GetRadius();
    }
}

float Circular::TranslateYToCentre() const {
    if (xyIsCentre) {
        return yAnchor;
    } else {
        return yAnchor + GetRadius();
    }
}

Vector2 Circular::TranslateXYToCentre() const {
    if (xyIsCentre) {
        return {xAnchor, yAnchor};
    } else {
        return {xAnchor + GetRadius(), yAnchor + GetRadius()};
    }
}

float Circular::TranslateXToCorner() const {
    if (xyIsCentre) {
        return xAnchor - GetRadius();
    } else {
        return xAnchor;
    }
}

float Circular::TranslateYToCorner() const {
    if (xyIsCentre) {
        return yAnchor - GetRadius();
    } else {
        return yAnchor;
    }
}

Vector2 Circular::TranslateXYToCorner() const {
    if (xyIsCentre) {
        return {xAnchor - GetRadius(), yAnchor - GetRadius()};
    } else {
        return {xAnchor, yAnchor};
    }
}

float Circular::GetRadius() const {
    return width / 2.0f;
}

void Circular::SetRadius(float radius) {
    if (radius < 0.0f) {
        CPPFX_THROW(std::invalid_argument, "Negative radius.");
    }
    if (radius == 0.0f) {
        CPPFX_WARN("In " + fxID + " " + ID + ": radius equals 0. Will not be visible and may break stuff.");
    }
    SetDimensions(radius * 2.0f);
}

float Circular::GetXTransformed() const {
    if (xyIsCentre) {
        return TranslateXToCorner();
    } else {
        return TranslateXToCentre();
    }
}

float Circular::GetYTransformed() const {
    if (xyIsCentre) {
        return TranslateYToCorner();
    } else {
        return TranslateYToCentre();
    }
}

Vector2 Circular::GetXYTransformed() const {
    if (xyIsCentre) {
        return TranslateXYToCorner();
    } else {
        return TranslateXYToCentre();
    }
}

// --- PersistentState ---

void PersistentState::SetPressed(bool flag) {
    if (pressed != flag) onChange.Arm();
    pressed = flag;
}

void PersistentState::Press() {
    if (pressed != true) onChange.Arm();
    pressed = true;
}

void PersistentState::Unpress() {
    if (pressed != false) onChange.Arm();
    pressed = false;
}

void PersistentState::SwitchPress() {
    onChange.Arm();
    pressed = !pressed;
}

bool PersistentState::IsPressed() const {
    return pressed;
}

// --- Padded ---

void Padded::SetPadding(float value) {
    if (value < 0.0f) {
        CPPFX_THROW(std::invalid_argument, "Negative padding.");
    }
    padding = value;
}

float Padded::GetPadding() const {
    return padding;
}

// --- HasPercentages ---

void HasPercentages::DoShowPercentage() {
    showPercentage = true;
}

void HasPercentages::DoNotShowPercentage() {
    showPercentage = false;
}

void HasPercentages::SetShowingPercentage(bool flag) {
    showPercentage = flag;
}

bool HasPercentages::IsShowingPercentage() const {
    return showPercentage;
}

std::string HasPercentages::FormatPercentage(float fraction) {
    const int tenths = (int)std::lround(fraction * 1000.0f);
    if (tenths % 10 == 0) return TextFormat("%d%%", tenths / 10);
    return TextFormat("%.1f%%", (float)tenths / 10.0f);
}

// needs <algorithm>, <cmath>, <limits>, <stdexcept>

// --- NumericValue ---

void NumericValue::SetValue(float value) {
    if (!IsValidValue(value)) {
        CPPFX_THROW(std::invalid_argument, "value must be a finite number.");
    }
    if (this->value != value) onChange.Arm();
    this->value = value;
}

bool NumericValue::SetValueSafe(float value) {
    if (IsValidValue(value)) {
        SetValue(value);
        return true;
    }
    return false;
}

void NumericValue::SetValueFromString(const std::string& stringValue) {
    const std::optional<float> parsed = StringToFloat(stringValue);
    if (!parsed) CPPFX_THROW(std::invalid_argument, "\"" + stringValue + "\" is not a number.");
    SetValue(*parsed);
}

float NumericValue::GetValue() const {
    return value;
}

float NumericValue::Round(float value, float step, float origin) {
    if (!IsValidValue(value) || !IsValidValue(origin) || !IsValidValue(step)) {
        CPPFX_THROW_NO_ITEM(std::invalid_argument, "NumericValue", "Round", "arguments must be finite numbers.");
    }
    if (step == 0.0f) CPPFX_THROW_NO_ITEM(std::invalid_argument, "NumericValue", "Round", "step equal to 0.");
    const float k = std::round((value - origin) / step);
    return origin + (k * step);
}

void NumericValue::RoundTo(float step, float origin) {
    SetValue(Round(value, step, origin));
}

float NumericValue::Step(float value, float step, float origin) {
    if (!IsValidValue(value) || !IsValidValue(origin) || !IsValidValue(step)) {
        CPPFX_THROW_NO_ITEM(std::invalid_argument, "NumericValue", "Step", "arguments must be finite numbers.");
    }
    if (step == 0.0f) CPPFX_THROW_NO_ITEM(std::invalid_argument, "NumericValue", "Step", "step equal to 0.");
    const float shifted = value + (step * (0.5f + GRID_TOLERANCE));
    if (!IsValidValue(shifted)) return shifted;
    return Round(shifted, step, origin);
}

void NumericValue::StepTo(float step, float origin) {
    SetValueSafe(Step(value, step, origin));
}

bool NumericValue::IsValidValue(float value) {
    return std::isfinite(value);
}

bool NumericValue::AreNearlyEqual(float a, float b) {
    const float scale = std::max({1.0f, std::abs(a), std::abs(b)});
    return AreNearlyEqual(a, b, std::numeric_limits<float>::epsilon() * scale);
}

bool NumericValue::AreNearlyEqual(float a, float b, float tolerance) {
    return std::abs(a - b) <= tolerance;
}

std::optional<float> NumericValue::StringToFloat(const std::string& text) {
    float result = 0.0f;
    const char* first = text.data();
    const char* last = first + text.size();
    if (first != last && *first == '+') {
        ++first;
        if (first != last && *first == '-') return std::nullopt; // "+-5"
    }
    auto [ptr, ec] = std::from_chars(first, last, result);
    if (ec != std::errc() || ptr != last || !IsValidValue(result)) return std::nullopt;
    return result;
}

// --- NumericBounds ---

void NumericBounds::SetUpperBound(float bound) {
    if (!IsValidValue(bound)) {
        CPPFX_THROW(std::invalid_argument, "upper bound must be a finite number.");
    }
    const bool fits = StringToFloat(numberFormat.Format(bound)) == bound;
    if (!fits) CPPFX_WARN("In " + GetFxID() + " " + ID + ": precision is lower than the upper bound's decimal places - rounding might go over it.");
    upperBound = bound;
    upperBoundEnabled = true;
    WarnIfBoundsInverted();
}

float NumericBounds::GetUpperBound() const { return upperBound; }

void NumericBounds::SetLowerBound(float bound) {
    if (!IsValidValue(bound)) {
        CPPFX_THROW(std::invalid_argument, "lower bound must be a finite number.");
    }
    const bool fits = StringToFloat(numberFormat.Format(bound)) == bound;
    if (!fits) CPPFX_WARN("In " + GetFxID() + " " + ID + ": precision is lower than the lower bound's decimal places - rounding might go below it.");
    lowerBound = bound;
    lowerBoundEnabled = true;
    WarnIfBoundsInverted();
}

float NumericBounds::GetLowerBound() const { return lowerBound; }

void NumericBounds::EnableUpperBound() { SetUpperBoundEnabled(true); }
void NumericBounds::DisableUpperBound() { SetUpperBoundEnabled(false); }
void NumericBounds::SetUpperBoundEnabled(bool flag) {
    upperBoundEnabled = flag;
    WarnIfBoundsInverted();
}
bool NumericBounds::IsUpperBoundEnabled() const { return upperBoundEnabled; }

void NumericBounds::EnableLowerBound() { SetLowerBoundEnabled(true); }
void NumericBounds::DisableLowerBound() { SetLowerBoundEnabled(false); }
void NumericBounds::SetLowerBoundEnabled(bool flag) {
    lowerBoundEnabled = flag;
    WarnIfBoundsInverted();
}
bool NumericBounds::IsLowerBoundEnabled() const { return lowerBoundEnabled; }

bool NumericBounds::IsValueAtUpperBound(float value) const {
    return upperBoundEnabled && (value >= upperBound || AreNearlyEqual(value, upperBound));
}

bool NumericBounds::IsValueAtUpperBound(float value, float tolerance) const {
    return upperBoundEnabled && (value >= upperBound || AreNearlyEqual(value, upperBound, tolerance));
}

bool NumericBounds::IsValueAtLowerBound(float value) const {
    return lowerBoundEnabled && (value <= lowerBound || AreNearlyEqual(value, lowerBound));
}

bool NumericBounds::IsValueAtLowerBound(float value, float tolerance) const {
    return lowerBoundEnabled && (value <= lowerBound || AreNearlyEqual(value, lowerBound, tolerance));
}

bool NumericBounds::IsAtUpperBound() const {
    return IsValueAtUpperBound(value);
}

bool NumericBounds::IsAtLowerBound() const {
    return IsValueAtLowerBound(value);
}

float NumericBounds::ClampTo(float value, float lowerBound, float upperBound) {
    if (value > upperBound) return upperBound;
    if (value < lowerBound) return lowerBound;
    return value;
}

float NumericBounds::ClampValue(float value) const {
    if (!IsValidValue(value)) return value;
    return ClampTo(value,
                   lowerBoundEnabled ? lowerBound : -std::numeric_limits<float>::infinity(),
                   upperBoundEnabled ? upperBound :  std::numeric_limits<float>::infinity());
}

void NumericBounds::Clamp() {
    SetValue(ClampValue(GetValue()));
}

float NumericBounds::GetGridOrigin() const {
    return lowerBoundEnabled ? lowerBound : 0.0f;
}

void NumericBounds::WarnIfBoundsInverted() const {
    if (upperBoundEnabled && lowerBoundEnabled && upperBound < lowerBound) {
        CPPFX_WARN("In " + GetFxID() + " " + ID + ": upper bound is below lower bound. Clamping won't work properly.");
    }
}
