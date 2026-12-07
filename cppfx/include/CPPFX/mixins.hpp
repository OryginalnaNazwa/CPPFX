#ifndef MIXINS_H
#define MIXINS_H

#include <functional>
#include <raylib.h>

#include "base_item.hpp"
#include "properties.hpp"


/**
 *  @file
 *  @brief Contains mixins that give widgets extra functionality.
 *  @details Circular, PersistentState, Padded and Embedded.
 */

namespace CPPFX {

/**
 *  @class Circular
 *  @brief Used for items in shape of a circle.
 *  @details Anchored at the centre or at the top-left corner. Width is the diameter.
 */
class Circular : public virtual Item {
public:

    /**
     *  @brief Checks whether the item was clicked.
     *  @details Uses circle collision check.
     *  @param mousePosition position of mouse during the click
     *  @returns true if the click was inside the circle.
     */
    virtual bool WasIClicked(Vector2 mousePosition) const override;

    /**
     *  @brief Sets x,y as the centre of the circle.
     */
    void MakeCentreBased();
    /**
     *  @brief Sets x,y as the top left corner of the circle.
     *  @details Circle inside a square of width by width. Default.
     */
    void MakeTopLeftBased();
    /**
     *  @brief Sets whether the x,y coordinates are of the circle's centre or top left corner.
     *  @param flag true - centre, false - top left
     */
    void SetCoordinatesBase(bool flag);
    /**
     *  @brief Checks whether x,y is centre of the circle.
     *  @returns true if it is
     */
    bool IsAnchoredAtCentre() const;

    /**
     *  @brief Gets x of the circle's centre.
     *  @details x unchanged if anchored at the centre, x + radius otherwise.
     *  @returns x coordinate of the circle's centre.
     */
    virtual float TranslateXToCentre() const;
    /**
     *  @brief Gets y of the circle's centre.
     *  @details y unchanged if anchored at the centre, y + radius otherwise.
     *  @returns y coordinate of the circle's centre.
     */
    virtual float TranslateYToCentre() const;
    /**
     *  @brief Gets x,y of the circle's centre.
     *  @details x,y unchanged if anchored at the centre, moved by radius otherwise.
     *  @returns x,y coordinates of the circle's centre.
     */
    virtual Vector2 TranslateXYToCentre() const;
    /**
     *  @brief Gets x of the circle's top-left corner.
     *  @details x unchanged if anchored at the corner, x - radius otherwise.
     *  @returns x coordinate of the circle's corner.
     */
    virtual float TranslateXToCorner() const;
    /**
     *  @brief Gets y of the circle's top-left corner.
     *  @details y unchanged if anchored at the corner, y - radius otherwise.
     *  @returns y coordinate of the circle's corner.
     */
    virtual float TranslateYToCorner() const;
    /**
     *  @brief Gets x,y of the circle's top-left corner.
     *  @details x,y unchanged if anchored at the corner, moved by radius otherwise.
     *  @returns x,y coordinates of the circle's corner.
     */
    virtual Vector2 TranslateXYToCorner() const;
    /**
     *  @brief Gets radius
     *  @details Radius is half of width.
     *  @returns radius
     */
    virtual float GetRadius() const;
    /**
     *  @brief Sets radius of the circle.
     *  @details Sets width and height to twice the radius.
     *  @param radius new radius
     *  @throws std::invalid_argument if radius is negative
     *  @note Prints a warning if radius is 0.
     */
    virtual void SetRadius(float radius);
    /**
     *  @brief Returns x of the opposite side.
     *  @returns x of the corner if in centre, x of the centre if in corner.
     *  @see TranslateXToCentre
     *  @see TranslateXToCorner
     */
    virtual float GetXTransformed() const;
    /**
     *  @brief Returns y of the opposite side.
     *  @returns y of the corner if in centre, y of the centre if in corner.
     *  @see TranslateYToCentre
     *  @see TranslateYToCorner
     */
    virtual float GetYTransformed() const;
    /**
     *  @brief Returns x,y of the opposite side.
     *  @returns x,y of the corner if in centre, x,y of the centre if in corner.
     *  @see TranslateXYToCentre
     *  @see TranslateXYToCorner
     */
    virtual Vector2 GetXYTransformed() const;

protected:
    /**
     *  @brief Constructor for circular items.
     *  @details Sets a custom border drawing method.
     *  @see Border
     */
    Circular() : Item(), xyIsCentre(false) {
        border.SetDrawingMethod([this](float, float, float, float){
            DrawRing(TranslateXYToCentre(), GetRadius(), GetRadius() + border.GetThickness(), 0.0f, 360.0f, 0, border.colour.GetColour());
        });
    }
    ~Circular() = default;

    bool xyIsCentre; ///< whether the x,y coordinates represent the centre of the circle or the top-left corner
};

/**
 *  @class PersistentState
 *  @brief Used for widgets with persistent state, ones that remember whether they have been clicked, for example.
 */
class PersistentState : public virtual Item {
public:
    Colour pressedColour; ///< colour while pressed

    /**
     *  @brief Sets whether the item is pressed.
     *  @details Calls onChange if the press value changed.
     *  @param flag true - pressed
     */
    void SetPressed(bool flag);
    /**
     *  @brief Sets pressed to true.
     *  @details Calls onChange if the press value changed.
     */
    void Press();
    /**
     *  @brief Sets pressed to false.
     *  @details Calls onChange if the press value changed.
     */
    void Unpress();
    /**
     *  @brief Toggles pressed.
     *  @details Calls onChange.
     */
    void SwitchPress();
    /**
     *  @brief Checks whether the item is pressed.
     *  @returns true if yes.
     */
    bool IsPressed() const;

protected:
    /**
     *  @brief Sets pressed colour to GRAY (as darker default colour)
     */
    PersistentState() : Item(), pressedColour(GRAY), pressed(false) {}
    PersistentState(const std::string& id, float w, float h) : Item(id, w, h), pressedColour(GRAY), pressed(false) {}
    ~PersistentState() = default;

    bool pressed; ///< whether the item is pressed.
};

/**
 *  @class Padded
 *  @brief Gives the padding functionality, used for spacing children inside an item.
 */
class Padded : public virtual Item { // this doesn't need to be derived from Item - should be for simplicity, or decide per mixin?
public:

    /**
     *  @brief Sets padding.
     *  @param value new padding value
     *  @throws std::invalid_argument if the padding is negative
     */
    virtual void SetPadding(float value);
    /**
     *  @brief Gets padding.
     *  @returns padding
     */
    float GetPadding() const;

protected:
    /**
     *  @brief Default padding is 10.
     */
    Padded() : Item(), padding(10.0f) {}
    ~Padded() = default;

    float padding; ///< distance between children
};

/**
 *  @class Embedded
 *  @brief For embedded widgets forming composite widgets.
 *  @details Hides unsafe Item methods as protected. The overrides only forward to Item -
 *           they exist to restrict access. Uses friends to limit boilerplate in the
 *           composites using the restricted methods.
 *  @note Doesn't hide them fully, a C++ limitation: they can still be called with the
 *        Item:: prefix, or through an Item pointer or reference, since access is checked
 *        against the static type. It stops accidental misuse and that's important.
 */
class Embedded : public virtual Item {
public:
    friend class Spinner;
    friend class EditableSpinner;
    friend class Button;
    friend class ComboBox;
    friend class SearchableDropDown;

    /**
     *  @see Item::DoFocusAction
     *  @note Embedded subclasses should check their own focus, since it's not controlled by GUI.
     */
    void DoFocusAction(float elapsedTime) override = 0;
    /*  Do this in subclasses:
        void DoFocusAction(float elapsedTime) {
            if (IsFocused()) SUBCLASS::DoFocusAction(elapsedTime);
        }
    */

protected:

    Embedded() : Item() {}
    ~Embedded() = default;

    void SetX(float x) override { Item::SetX(x); }
    void SetY(float y) override { Item::SetY(y); }
    void SetXY(float x, float y) override { Item::SetXY(x, y); }
    void SetXY(Vector2 xy) override { Item::SetXY(xy); }
    void SetXY(float xy) override { Item::SetXY(xy); }
    void SetHeight(float value) override { Item::SetHeight(value); }
    void SetWidth(float value) override { Item::SetWidth(value); }
    void SetDimensions(float width, float height) override { Item::SetDimensions(width, height); }
    void SetDimensions(Vector2 dimensions) override { Item::SetDimensions(dimensions); }
    void SetDimensions(float value) override { Item::SetDimensions(value); }
    void SetToScreen() override { Item::SetToScreen(); }
    void SetToWorld() override { Item::SetToWorld(); }
    void ConsumeClicks() override { Item::ConsumeClicks(); }
    void LetClicksThrough() override { Item::LetClicksThrough(); }
    bool DoesEatClicks() const override { return Item::DoesEatClicks(); }
    void SetID(const std::string& id) override { Item::SetID(id); }
    const std::string& GetID() const override { return Item::GetID(); }
    void SetPriority(int value) override { Item::SetPriority(value); }
    void MoveUpPriority() override { Item::MoveUpPriority(); }
    void MoveDownPriority() override { Item::MoveDownPriority(); }
    size_t GetPriority() const override { return Item::GetPriority(); }
};

/**
 *  @class HasPercentages
 *  @brief Used for widgets that can show percentages.
 *  @details Holds whether they're shown and formats them.
 */
class HasPercentages {
public:
    void DoShowPercentage();
    void DoNotShowPercentage();
    void SetShowingPercentage(bool flag);
    bool IsShowingPercentage() const;

    /**
     *  @brief Formats a fraction as a percentage, rounded to one decimal place.
     *  @param fraction e.g. 0.425 gives "42.5%", 0.42 gives "42%"
     */
    static std::string FormatPercentage(float fraction);

protected:
    explicit HasPercentages(bool show) : showPercentage(show) {}
    ~HasPercentages() = default;

    bool showPercentage;
};

/**
 *  @class NumericValue
 *  @brief Used for widgets that hold a single numeric value.
 *  @details Rejects NaN and infinities. Also holds static helpers usable without a widget.
 */
class NumericValue : public virtual Item {
public:
    NumberFormat numberFormat;

    /**
     *  @brief Sets the value.
     *  @param value new value
     *  @throws std::invalid_argument if the value is NaN or infinite
     */
    virtual void SetValue(float value);
    /**
     *  @brief Sets the value, or does nothing if it's NaN or infinite.
     *  @details Goes through SetValue, so overrides still apply.
     *  @param value new value
     *  @return true if value was changed
     *  @see SetValue
     */
    bool SetValueSafe(float value);
    /**
     *  @brief Sets value based on a string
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

    static constexpr float GRID_TOLERANCE = 0.001f; ///< fraction of a step a value can be off the grid and still count as on it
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
    NumericValue() : value(0.0f) {}
    ~NumericValue() = default;

    float value; ///< the held value, always finite
};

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
     *  @brief Sets the upper bound and enables it.
     *  @param bound new upper bound
     *  @throws std::invalid_argument if the bound is NaN or infinite
     *  @note Prints a warning if both bounds are enabled and the upper one is below the lower one.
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
     *  @note Prints a warning if both bounds are enabled and the lower one is above the upper one.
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
     *  @brief Clamps current value.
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
    NumericBounds() : upperBound(100.0f), lowerBound(0.0f), upperBoundEnabled(false), lowerBoundEnabled(false) {}
    ~NumericBounds() = default;

    float upperBound;       ///< upper bound, kept while disabled
    float lowerBound;       ///< lower bound, kept while disabled
    bool upperBoundEnabled; ///< whether the upper bound is in use
    bool lowerBoundEnabled; ///< whether the lower bound is in use

private:
    /**
     *  @brief Prints a warning if both bounds are enabled and the upper one is below the lower one.
     */
    void WarnIfBoundsInverted() const;
};

}

#endif // MIXINS_H
