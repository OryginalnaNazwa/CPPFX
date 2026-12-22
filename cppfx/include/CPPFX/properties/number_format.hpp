#ifndef CPPFX_NUMBER_FORMAT_H
#define CPPFX_NUMBER_FORMAT_H

#include <string>  // for string

#include "property.hpp"

/**
 *  @file
 *  @brief Contains NumberFormat.
 */

namespace CPPFX {

/**
 *  @class NumberFormat
 *  @brief Turns floats into text and back.
 *  @details Fixed number of decimals, with trailing zeros kept or trimmed.
 *           Ignores the locale, so the decimal point is always a dot.
 *           Usable without a widget through the static functions.
 */
class NumberFormat : public Property {
public:
    /**
     *  @brief What happens to zeros at the end of the decimals.
     *  @details KEEP - "3.00", "2.50"; TRIM_WHOLE - "3", "2.50"; TRIM - "3", "2.5".
     */
    enum TrailingZeros { KEEP, TRIM_WHOLE, TRIM };

    static constexpr int MAX_PRECISION = 9; ///< enough digits to tell any two floats apart

    /**
     *  @param precision number of decimals, 0 - 9
     *  @param zeros what happens to trailing zeros
     *  @throws std::out_of_range if precision is outside 0 - 9
     *  @note Prints a warning if precision is above 7.
     *  @see SetPrecision
     */
    explicit NumberFormat(int precision, TrailingZeros zeros = TrailingZeros::TRIM_WHOLE);
    /**
     *  @brief Sets 2 decimals and TRIM_WHOLE.
     */
    explicit NumberFormat(Item* owner = nullptr, const std::string& ID = "") : Property("NumberFormat", owner, ID) {}

    /**
     *  @brief Sets the number of decimals.
     *  @details A float holds about 7 significant digits, counting both sides of the point,
     *           so decimals past that are noise. Up to 9 is accepted, as 9 digits are enough
     *           to tell any two floats apart.
     *  @param digits 0 - 9
     *  @throws std::out_of_range if digits is outside 0 - 9
     *  @note Prints a warning if digits is above 7.
     */
    void SetPrecision(int digits);
    /**
     *  @returns number of decimals
     */
    int GetPrecision() const;
    /**
     *  @brief Sets what happens to trailing zeros.
     *  @param mode KEEP, TRIM_WHOLE or TRIM
     */
    void SetTrailingZeros(TrailingZeros mode);
    /**
     *  @returns current trailing zeros mode
     */
    TrailingZeros GetTrailingZeros() const;

    bool operator==(const NumberFormat& other) const; ///< same precision and trailing zeros mode

    /**
     *  @brief Formats a value with this format's settings.
     *  @param value value to format
     *  @returns the value as text
     */
    std::string Format(float value) const;
    /**
     *  @brief Formats a fraction as a percentage with this format's settings.
     *  @details 0.425 at precision 1 gives "42.5%".
     *  @param fraction 1 is 100%
     *  @returns the percentage as text, with the % sign
     */
    std::string FormatPercentage(float fraction) const;

    /**
     *  @brief Formats a value.
     *  @details Rounds to the precision. A value that rounds to zero loses its minus sign.
     *  @param value value to format
     *  @param precision number of decimals, 0 - 9
     *  @param zeros what happens to trailing zeros
     *  @returns the value as text
     *  @throws std::out_of_range if precision is outside 0 - 9
     */
    static std::string Format(float value, int precision, TrailingZeros zeros);

    /**
     *  @brief Rounds a value to this format's precision.
     *  @param value value to round
     *  @returns the value as Format shows it, NaN and infinities unchanged
     */
    float Round(float value) const;
    /**
     *  @brief Rounds a value to a number of decimals.
     *  @param value value to round
     *  @param precision number of decimals, 0 - 9
     *  @returns the value as Format shows it, NaN and infinities unchanged
     *  @throws std::out_of_range if precision is outside 0 - 9
     */
    static float Round(float value, int precision);

private:
    int precision = 2;                        ///< number of decimals
    TrailingZeros trailingZeros = TRIM_WHOLE; ///< what happens to trailing zeros

    static void CheckPrecision(int digits); ///< throws if digits is outside 0 - MAX_PRECISION
};

}

#endif // CPPFX_NUMBER_FORMAT_H
