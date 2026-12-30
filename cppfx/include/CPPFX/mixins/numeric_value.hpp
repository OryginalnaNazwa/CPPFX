#ifndef CPPFX_NUMERIC_VALUE_H
#define CPPFX_NUMERIC_VALUE_H

#include <optional>  // for optional
#include <string>    // for string

#include "../base_item.hpp"
#include "../properties/number_format.hpp"

/**
 *  @file
 *  @brief Contains NumericValue.
 */

namespace CPPFX {

/**
 *  @class NumericValue
 *  @brief Used for widgets that hold a single numeric value.
 *  @details Rejects NaN and infinities. Also holds static helpers usable without a widget.
 */
class NumericValue : public virtual Item {
public:
    static constexpr float GRID_TOLERANCE = 0.001f; ///< fraction of a step a value can be off the grid and still count as on it

    NumberFormat numberFormat{this, "numberFormat"}; ///< how the value is shown

    /**
     *  @brief Sets the value.
     *  @details Calls onChange if the value changed.
     *  @param value new value
     *  @throws std::invalid_argument if the value is NaN or infinite
     */
    virtual void SetValue(float value);
    /**
     *  @brief Sets the value, or does nothing if it's NaN or infinite.
     *  @details Goes through SetValue, so overrides still apply.
     *  @param value new value
     *  @returns true if the value was valid, false if it was ignored
     *  @see SetValue
     */
    bool SetValueSafe(float value);
    /**
     *  @brief Sets value based on a string
     *  @param stringValue text to be read as a number
     *  @throws std::invalid_argument if the text isn't a finite number
     *  @see SetValue
     *  @see StringToFloat
     */
    void SetValueFromString(const std::string& stringValue);
    /**
     *  @brief Gets the value.
     *  @returns value
     */
    float GetValue() const;

    /**
     *  @brief Rounds value to what it should be by going n steps from origin
     *  @details Rounds against floating point arithmetic - a hundred 0.01 steps should give 1, but they'll give something like 0.99999934.
     *  @param value value to be rounded
     *  @param step value of each step
     *  @param origin starting point
     *  @returns rounded value
     *  @throws std::invalid_argument if step is 0, or any argument is NaN or infinite
     */
    static float Round(float value, float step, float origin);
    /**
     *  @brief Rounds the held value to what it should be by going n steps from origin.
     *  @details Goes through SetValue.
     *  @see Round
     */
    virtual void RoundTo(float step, float origin);
    /**
     *  @brief Goes one step from a value to the next point of the grid made by step and origin.
     *  @details A value off the grid goes to the nearest grid point in that direction - with step 5
     *           and origin 0, 7 goes to 10 and, with step -5, to 5. A value less than GRID_TOLERANCE
     *           of a step off the grid counts as on it, so float drift doesn't skip or repeat a point.
     *  @param value value to step from
     *  @param step size of the step, negative to go down
     *  @param origin a point of the grid
     *  @returns the next grid point, infinite if that's past the float range
     *  @throws std::invalid_argument if step is 0, or any argument is NaN or infinite
     */
    static float Step(float value, float step, float origin);
    /**
     *  @brief Goes one step from the held value to the next point of the grid.
     *  @details Goes through SetValue. Does nothing if the step goes past the float range.
     *  @see Step
     */
    virtual void StepTo(float step, float origin);

    /**
     *  @brief Checks whether the given value is valid.
     *  @details Wrapper over std::isfinite.
     *  @param value value to be checked
     *  @returns true if value is finite
     */
    static bool IsValidValue(float value);
    /**
     *  @brief Checks whether two values are equal within the default tolerance.
     *  @details Machine epsilon, scaled by the larger magnitude when it's above 1.
     *           Absolute below 1, so not meant for comparing very small numbers.
     *  @returns true if they are
     */
    static bool AreNearlyEqual(float a, float b);
    /**
     *  @brief Checks whether two values are equal within a given tolerance.
     *  @param a first value
     *  @param b second value
     *  @param tolerance largest difference still counted as equal
     *  @returns true if they are
     */
    static bool AreNearlyEqual(float a, float b, float tolerance);
    /**
     *  @brief Turns std::string into a float
     *  @details Wrapper over std::from_chars. Also accepts a leading '+'.
     *  @param text text to be parsed into a number
     *  @returns std::nullopt if parsed value is invalid, float value otherwise
     */
    static std::optional<float> StringToFloat(const std::string& text);

protected:
    /**
     *  @brief Value starts at 0.
     */
    NumericValue() = default;
    ~NumericValue() = default;

    float value = 0.0f; ///< the held value, always finite
};

}

#endif // CPPFX_NUMERIC_VALUE_H
