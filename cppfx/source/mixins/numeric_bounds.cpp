#include "../../include/CPPFX/mixins/numeric_bounds.hpp"
#include "../../include/CPPFX/macros.hpp"
#include <limits>     // for numeric_limits
#include <stdexcept>  // for invalid_argument

using namespace CPPFX;

// --- NumericBounds ---

void NumericBounds::SetValue(float value) {
    NumericValue::SetValue(ClampValue(value));
}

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

// --- NumericBoundsLocked ---

void NumericBoundsLocked::SetUpperBoundEnabled(bool flag) {
    if (!flag) CPPFX_THROW(std::invalid_argument, "upper bound can't be disabled.");
    NumericBounds::SetUpperBoundEnabled(true);
}

void NumericBoundsLocked::SetLowerBoundEnabled(bool flag) {
    if (!flag) CPPFX_THROW(std::invalid_argument, "lower bound can't be disabled.");
    NumericBounds::SetLowerBoundEnabled(true);
}
