#include "../../include/CPPFX/properties/number_format.hpp"
#include "../../include/CPPFX/macros.hpp"
#include <charconv>   // for to_chars, chars_format, from_chars
#include <cmath>      // for isfinite
#include <cstddef>    // for size_t
#include <stdexcept>  // for out_of_range

using namespace CPPFX;

NumberFormat::NumberFormat(int precision, TrailingZeros zeros) : Property("NumberFormat"), precision(0), trailingZeros(zeros) {
    SetPrecision(precision);
}

bool NumberFormat::operator==(const NumberFormat& other) const {
    return precision == other.precision && trailingZeros == other.trailingZeros;
}

void NumberFormat::SetPrecision(int digits) {
    try {
        CheckPrecision(digits);
    } catch (const std::out_of_range& e) {
        CPPFX_THROW_PROPERTY(std::out_of_range, e.what());
    }
    if (digits > 7) CPPFX_WARN("In NumberFormat: precision above 7 - floats hold about 7 significant digits, the rest is noise.");
    precision = digits;
}

int NumberFormat::GetPrecision() const { return precision; }
void NumberFormat::SetTrailingZeros(TrailingZeros mode) { trailingZeros = mode; }
NumberFormat::TrailingZeros NumberFormat::GetTrailingZeros() const { return trailingZeros; }

std::string NumberFormat::Format(float value) const {
    return Format(value, precision, trailingZeros);
}

std::string NumberFormat::FormatPercentage(float fraction) const {
    return Format(fraction * 100.0f) + "%";
}

std::string NumberFormat::Format(float value, int precision, TrailingZeros zeros) {
    CheckPrecision(precision);
    char buffer[64]; // FLT_MAX in fixed notation with 9 decimals is 50 characters
    auto [end, ec] = std::to_chars(buffer, buffer + sizeof(buffer), value, std::chars_format::fixed, precision);
    std::string text(buffer, end);

    if (text.front() == '-' && text.find_first_not_of("-0.") == std::string::npos) {
        text.erase(0, 1); // rounded to zero, so no minus
    }
    const size_t point = text.find('.');
    if (point == std::string::npos || zeros == TrailingZeros::KEEP) return text;

    const size_t lastDigit = text.find_last_not_of('0');
    if (lastDigit == point) {
        text.erase(point); // whole number: both trimming modes drop the decimals
    } else if (zeros == TrailingZeros::TRIM) {
        text.erase(lastDigit + 1);
    }
    return text;
}

float NumberFormat::Round(float value) const {
    return Round(value, precision);
}

float NumberFormat::Round(float value, int precision) {
    CheckPrecision(precision);
    if (!std::isfinite(value)) return value;
    const std::string text = Format(value, precision, TrailingZeros::KEEP);
    float result = value;
    std::from_chars(text.data(), text.data() + text.size(), result);
    return result;
}

void NumberFormat::CheckPrecision(int digits) {
    if (digits < 0 || digits > MAX_PRECISION) {
        CPPFX_THROW_NO_ITEM(std::out_of_range, "NumberFormat", "CheckPrecision", "Precision must be between 0 and 9.");
    }
}
