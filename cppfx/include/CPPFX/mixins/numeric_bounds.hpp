#ifndef CPPFX_NUMERIC_BOUNDS_H
#define CPPFX_NUMERIC_BOUNDS_H

#include "numeric_value.hpp"

/**
 *  @file
 *  @brief Contains NumericBounds.
 */

namespace CPPFX {

/**
 *  @class NumericBounds
 *  @brief Used for widgets whose value can be bounded from above, below, or both.
 *  @details Bounds are inclusive. A disabled bound keeps its value, so it can be switched
 *           off and back on. Setting a bound enables it. Bounds apply to values set
 *           afterwards - call Clamp to apply them to the current one.
 */
class NumericBounds : virtual public NumericValue {
public:
    /**
     *  @brief Sets the value, clamped to the enabled bounds.
     *  @param value new value
     *  @throws std::invalid_argument if the value is NaN or infinite
     */
    void SetValue(float value) override;
    /**
     *  @brief Sets the upper bound and enables it.
     *  @param bound new upper bound
     *  @throws std::invalid_argument if the bound is NaN or infinite
     *  @note Prints a warning if both bounds are enabled and the upper one is below the lower one, or if the bound
     *        has more decimals than numberFormat's precision.
     */
    virtual void SetUpperBound(float bound);
    /**
     *  @brief Gets the upper bound, enabled or not.
     *  @returns upper bound
     */
    virtual float GetUpperBound() const;
    /**
     *  @brief Sets the lower bound and enables it.
     *  @param bound new lower bound
     *  @throws std::invalid_argument if the bound is NaN or infinite
     *  @note Prints a warning if both bounds are enabled and the lower one is above the upper one, or if the bound
     *        has more decimals than numberFormat's precision.
     */
    virtual void SetLowerBound(float bound);
    /**
     *  @brief Gets the lower bound, enabled or not.
     *  @returns lower bound
     */
    virtual float GetLowerBound() const;

    /**
     *  @brief Enables the upper bound with its last value.
     *  @note Prints a warning if this leaves the bounds inverted.
     */
    virtual void EnableUpperBound();
    /**
     *  @brief Disables the upper bound. Its value is kept.
     */
    virtual void DisableUpperBound();
    /**
     *  @brief Sets whether the upper bound is enabled.
     *  @param flag true - enabled
     *  @note Prints a warning if enabling leaves the bounds inverted.
     */
    virtual void SetUpperBoundEnabled(bool flag);
    /**
     *  @brief Checks whether the upper bound is enabled.
     *  @returns true if it is
     */
    bool IsUpperBoundEnabled() const;
    /**
     *  @brief Enables the lower bound with its last value.
     *  @note Prints a warning if this leaves the bounds inverted.
     */
    virtual void EnableLowerBound();
    /**
     *  @brief Disables the lower bound. Its value is kept.
     */
    virtual void DisableLowerBound();
    /**
     *  @brief Sets whether the lower bound is enabled.
     *  @param flag true - enabled
     *  @note Prints a warning if enabling leaves the bounds inverted.
     */
    virtual void SetLowerBoundEnabled(bool flag);
    /**
     *  @brief Checks whether the lower bound is enabled.
     *  @returns true if it is
     */
    bool IsLowerBoundEnabled() const;

    /**
     *  @brief Checks whether a value is at or above the upper bound.
     *  @details Uses the default tolerance, so a value drifted just below the bound still counts.
     *  @param value value to check
     *  @returns true if it is, false if it isn't or the bound is disabled
     *  @see NumericValue::AreNearlyEqual
     */
    bool IsValueAtUpperBound(float value) const;
    /**
     *  @brief Checks whether a value is at or above the upper bound, within a given tolerance.
     *  @param value value to check
     *  @param tolerance largest distance below the bound still counted as at it
     *  @returns true if it is, false if it isn't or the bound is disabled
     */
    bool IsValueAtUpperBound(float value, float tolerance) const;
    /**
     *  @brief Checks whether a value is at or below the lower bound.
     *  @details Uses the default tolerance, so a value drifted just above the bound still counts.
     *  @param value value to check
     *  @returns true if it is, false if it isn't or the bound is disabled
     *  @see NumericValue::AreNearlyEqual
     */
    bool IsValueAtLowerBound(float value) const;
    /**
     *  @brief Checks whether a value is at or below the lower bound, within a given tolerance.
     *  @param value value to check
     *  @param tolerance largest distance above the bound still counted as at it
     *  @returns true if it is, false if it isn't or the bound is disabled
     */
    bool IsValueAtLowerBound(float value, float tolerance) const;
    /**
     *  @brief Checks whether the current value is at or above the upper bound.
     *  @returns true if it is, false if it isn't or the bound is disabled
     *  @see IsValueAtUpperBound
     */
    bool IsAtUpperBound() const;
    /**
     *  @brief Checks whether the current value is at or below the lower bound.
     *  @returns true if it is, false if it isn't or the bound is disabled
     *  @see IsValueAtLowerBound
     */
    bool IsAtLowerBound() const;

    /**
     *  @brief Clamps a value to given bounds.
     *  @details Exact, no tolerance. With inverted bounds the result is always one of the two bounds.
     *  @param value value to clamp
     *  @param lowerBound lower bound
     *  @param upperBound upper bound
     *  @returns clamped value
     */
    static float ClampTo(float value, float lowerBound, float upperBound);
    /**
     *  @brief Gets a value clamped to enabled bounds
     *  @details NaN and infinities are returned unchanged, so SetValue can reject them.
     *  @param value value to be clamped
     *  @returns clamped value
     *  @see ClampTo
     */
    float ClampValue(float value) const;
    /**
     *  @brief Clamps the current value to the enabled bounds.
     *  @details Goes through SetValue.
     */
    void Clamp();

    /**
     *  @brief Where a grid of steps starts.
     *  @returns the lower bound if it's enabled, 0 otherwise
     *  @see NumericValue::Step
     */
    virtual float GetGridOrigin() const;

protected:
    /**
     *  @brief Both bounds disabled, upper at 100, lower at 0.
     */
    NumericBounds() = default;
    ~NumericBounds() = default;

    float upperBound = 100.0f;      ///< upper bound, kept while disabled
    float lowerBound = 0.0f;        ///< lower bound, kept while disabled
    bool upperBoundEnabled = false; ///< whether the upper bound is in use
    bool lowerBoundEnabled = false; ///< whether the lower bound is in use

private:
    /**
     *  @brief Prints a warning if both bounds are enabled and the upper one is below the lower one.
     */
    void WarnIfBoundsInverted() const;
};

// --- NumericBoundsLocked ---

/**
 *  @class NumericBoundsLocked
 *  @brief NumericBounds with both bounds always enabled.
 *  @details For widgets that can't work without both bounds, like Slider.
 */
class NumericBoundsLocked : public NumericBounds {
public:
    /**
     *  @brief Enables the upper bound.
     *  @param flag must be true
     *  @throws std::invalid_argument if flag is false - the bound can't be disabled
     */
    void SetUpperBoundEnabled(bool flag) override;
    /**
     *  @brief Enables the lower bound.
     *  @param flag must be true
     *  @throws std::invalid_argument if flag is false - the bound can't be disabled
     */
    void SetLowerBoundEnabled(bool flag) override;

protected:
    /**
     *  @brief Both bounds enabled, upper at 100, lower at 0.
     */
    NumericBoundsLocked() {
        upperBoundEnabled = true;
        lowerBoundEnabled = true;
    }
    ~NumericBoundsLocked() = default;
};

}

#endif // CPPFX_NUMERIC_BOUNDS_H
