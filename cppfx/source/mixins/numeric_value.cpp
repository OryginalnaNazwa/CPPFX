#include "../../include/CPPFX/mixins/numeric_value.hpp"
#include "../../include/CPPFX/macros.hpp"
#include <algorithm>     // for max
#include <charconv>      // for from_chars
#include <cmath>         // for round, isfinite, abs
#include <limits>        // for numeric_limits
#include <stdexcept>     // for invalid_argument
#include <system_error>  // for errc

using namespace CPPFX;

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
    float rounded = value;
    try {
        rounded = Round(value, step, origin);
    } catch (const std::invalid_argument& e) {
        CPPFX_THROW(std::invalid_argument, e.what());
    }
    SetValue(rounded); // outside, its errors name the widget already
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
    float stepped = value;
    try {
        stepped = Step(value, step, origin);
    } catch (const std::invalid_argument& e) {
        CPPFX_THROW(std::invalid_argument, e.what());
    }
    SetValueSafe(stepped);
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
