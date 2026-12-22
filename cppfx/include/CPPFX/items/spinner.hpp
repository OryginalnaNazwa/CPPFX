#ifndef CPPFX_SPINNER_H
#define CPPFX_SPINNER_H

#include <string>    // for string
#include <vector>    // for vector
#include <raylib.h>

#include "../base_item.hpp"
#include "../properties/border.hpp"
#include "../properties/callback.hpp"
#include "../properties/font.hpp"
#include "../mixins/numeric_bounds.hpp"
#include "button.hpp"

/**
 *  @file
 *  @brief Contains Spinner.
 */

namespace CPPFX {

/**
 *  @class Spinner
 *  @brief A value picker. Use buttons to increase or decrease value.
 *  @details Can wrap around. Composed of buttons. Has border. Has font. Bounds come from NumericBounds and are inclusive.
 *           Steps land on a grid counted from the lower bound if it's enabled, otherwise from 0 - with step 5 and
 *           no lower bound, 7 goes up to 10 and down to 5. The value is shown with numberFormat.
 *           Width includes the buttons.
 */
class Spinner : virtual public Item, public virtual NumericBounds {
public:
    void GetProperties(std::vector<Property*>& out) override; ///< Item's, plus numberFormat, font, showBorder
    void GetParts(std::vector<Item*>& out) override; ///< Item's, plus incrementButton, decrementButton

    EmbeddedButton incrementButton{this, "incrementButton"}; ///< its onClick calls Increment by default, can be replaced
    EmbeddedButton decrementButton{this, "decrementButton"}; ///< its onClick calls Decrement by default, can be replaced

    Font font{this, "font"}; ///< font of the shown value
    Border showBorder{this, "showBorder"}; ///< border around the shown value

    Spinner()
        : Item("Spinner", 200.0f, 100.0f) {
            font.SetFontSize(height / 2.0f);
            Initialise();
    }
    /**
     *  @brief Constructor for derived spinners.
     *  @details Same as the default one - the parameter is unused, the most derived class sets the fxID.
     */
    explicit Spinner(const std::string& /*fxID*/)
        : Item("Spinner", 200.0f, 100.0f) {
            font.SetFontSize(height / 2.0f);
            Initialise();
    }

    void DrawMyself() const override;
    void DoFocusAction(float dt) override; ///< updates the buttons
    /**
     *  @brief Focuses the clicked button and arms its onClick.
     */
    void DoFocusAction(float dt, Vector2 mousePosition) override;
    void DoHoverAction(float dt, const Vector2 mousePosition) override; ///< hovers the button under the cursor
    void Dehover() override; ///< also dehovers the buttons
    /**
     *  @see Item::WasIClicked
     *  @details Reaches the buttons' right edge, past width by showBorder's thickness.
     */
    bool WasIClicked(Vector2 mousePosition) const override;

    void GetCallbacks(std::vector<Callback*>& out) override; ///< Item's, plus onClick, onHover and onDehover of the buttons

    void SetToScreen() override;
    void SetToWorld() override;

    /**
     *  @brief Sets the current value.
     *  @details Clamps to the enabled bounds, then rounds to numberFormat's precision, so the
     *           value is always what's shown. Calls onChange only if the value changed.
     *  @param value new value
     *  @throws std::invalid_argument if the value is NaN or infinite
     */
    void SetValue(float value) override;
    /**
     *  @brief Sets by how much will the value be incremented/decremented after a button press.
     *  @param step new step, positive
     *  @throws std::invalid_argument if the step isn't positive, or is NaN or infinite
     *  @note Prints a warning if the step has more decimals than numberFormat's precision - the value
     *        is rounded after every step, so it would get stuck or skip.
     *  @note Prints a warning if the step is bigger than the range between the enabled bounds.
     */
    void SetStep(float step);
    float GetStep() const; ///< by how much one button press changes the value
    /**
     *  @brief Makes the value wrap around between the bounds.
     *  @details Going past the upper bound gives the lower one and the other way round. Needs both bounds enabled.
     */
    void AllowWrap();
    void StopWrapping(); ///< makes the value stop at the bounds. Default
    void SetWrap(const bool flag); ///< true - wraps around
    bool IsWrapAllowed() const; ///< true if the value wraps around

    /**
     *  @brief Sets the distance between the edge and the shown value.
     *  @param margin the new value
     *  @throws std::invalid_argument if the margin is negative
     */
    virtual void SetValueMargin(float margin);
    virtual float GetValueMargin() const; ///< distance between the edge and the shown value

    /**
     *  @see Item::SetX
     *  @details Moves the buttons too.
     */
    void SetX(float x) override;
    /**
     *  @see Item::SetY
     *  @details Moves the buttons too.
     */
    void SetY(float y) override;
    /**
     *  @see Item::SetWidth
     *  @details Width includes the buttons, so the shown value gets what's left. Moves the buttons to the new right edge.
     */
    void SetWidth(float value) override;
    /**
     *  @see Item::SetHeight
     *  @details Updates buttons height - each gets half.
     */
    void SetHeight(float value) override;

    /**
     *  @brief Sets the width of the buttons.
     *  @details Keeps the total width - the shown value gets the difference.
     *  @param value new width of the buttons
     *  @throws std::invalid_argument if value is negative.
     */
    void SetButtonsWidth(float value);

    /**
     *  @see Item::GetTotalWidth
     *  @details width, plus showBorder and border on both sides
     */
    float GetTotalWidth() const override;
    /**
     *  @see Item::GetTotalHeight
     *  @details height, plus showBorder and border on both sides
     */
    float GetTotalHeight() const override;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

protected:
    float valueMargin = 10.0f; ///< distance between the edge and the shown value

    float stepValue = 1.0f; ///< single press increase/decrease
    bool allowWrap = false; ///< causes overflow and underflow of values: max + step = min, min - step = max.

    void Initialise(); ///< Sets up buttons
    void Increment(); ///< Goes one step up the grid
    void Decrement(); ///< Goes one step down the grid
};

}

#endif // CPPFX_SPINNER_H
