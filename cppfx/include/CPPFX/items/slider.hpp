#ifndef CPPFX_SLIDER_H
#define CPPFX_SLIDER_H

#include <string>    // for string
#include <vector>    // for vector
#include <raylib.h>

#include "../base_item.hpp"
#include "../properties/colour.hpp"
#include "../mixins/numeric_bounds.hpp"

/**
 *  @file
 *  @brief Contains Slider.
 */

namespace CPPFX {

/**
 *  @class Slider
 *  @brief Horizontal bar with a handle that can be dragged to pick a value.
 *  @details The value goes from the lower bound to the upper one, 0 to 1 by default.
 *           Both bounds are always enabled. Clicking moves the handle to the click,
 *           holding the mouse button drags it. colour is the handle's colour.
 */
class Slider : public virtual Item, public virtual NumericBoundsLocked {
public:
    Colour barColour{this, "barColour"};                     ///< colour of the bar
    Colour smallerCircleColour{this, "smallerCircleColour"}; ///< colour of the circle inside the handle

    /**
     *  @brief Default size 200 x 40, bounds 0 - 1.
     */
    Slider() : Item("Slider", 200.0f, 40.0f) {
        barColour.SetColour(GREY);
        smallerCircleColour.SetColour(DARKGREY);
        SetUpperBound(1.0f);
        SetLowerBound(0.0f);
    }

    void DoHoverAction(float dt, const Vector2 mousePosition) override; ///< follows the cursor if enabled
    void DoFocusAction(float dt) override; ///< drags the handle while the mouse button is held
    void DoFocusAction(float dt, Vector2 mousePosition) override; ///< moves the handle to the click
    void DrawMyself() const override;
    bool WasIClicked(Vector2 mousePosition) const override; ///< covers the whole handle, also where it sticks out past the ends of the bar

    /**
     *  @brief Sets the value as a fraction of the way from the lower bound to the upper one.
     *  @details 0 is the lower bound, 1 the upper one. Goes through SetValue, so it's clamped.
     *  @param fraction new position
     *  @throws std::invalid_argument if the resulting value is NaN or infinite
     */
    void SetFraction(float fraction);
    /**
     *  @brief Gets how far the value is from the lower bound to the upper one.
     *  @returns 0 - 1, 0 if the upper bound isn't above the lower one
     */
    float GetFraction() const;

    /**
     *  @details The taller of the height and the handle, plus the border.
     *  @see Item::GetTotalHeight
     */
    float GetTotalHeight() const override;
    /**
     *  @details Counts the handle sticking out on both ends.
     *  @see Item::GetTotalWidth
     */
    float GetTotalWidth() const override;

    /**
     *  @brief Sets the thickness of the bar.
     *  @details 0 hides the bar
     *  @param factorOfHeight thickness as a fraction of the height
     *  @throws std::invalid_argument if it's outside [0, 1]
     */
    void SetBarThickness(float factorOfHeight);
    float GetBarThickness() const; ///< thickness of the bar as a fraction of the height
    /**
     *  @brief Sets the radius of the handle.
     *  @param radius new radius
     *  @throws std::invalid_argument if the radius is negative
     *  @note Prints a warning if the smaller circle covers the whole handle.
     */
    void SetHandleRadius(float radius);
    float GetHandleRadius() const; ///< radius of the handle
    /**
     *  @brief Sets the radius of the circle inside the handle.
     *  @param radius new radius
     *  @throws std::invalid_argument if the radius is negative
     *  @note Prints a warning if it covers the whole handle.
     */
    void SetSmallerCircleRadius(float radius);
    float GetSmallerCircleRadius() const; ///< radius of the circle inside the handle

    void DoFollowHover();                ///< handle follows the cursor while hovered
    void DoNotFollowHover();             ///< handle moves only on click and drag. Default
    void SetFollowingHover(bool flag);   ///< true - follows the cursor while hovered
    bool IsFollowingHover() const;       ///< true if the handle follows the cursor while hovered

    void GetProperties(std::vector<Property*>& out) override; ///< Item's, plus numberFormat, barColour, smallerCircleColour

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

protected:
    float barThickness = 0.25f;        ///< thickness of the bar as a fraction of the height
    float handleRadius = 20.0f;        ///< radius of the handle
    float smallerCircleRadius = 10.0f; ///< radius of the circle inside the handle
    bool followsHover = false;         ///< whether the handle follows the cursor while hovered

    /**
     *  @brief Sets the value from a distance from the left edge.
     *  @details Does nothing if the width is 0.
     *  @param offset distance from the left edge, in pixels
     */
    void SetFromOffset(float offset);
};

}

#endif // CPPFX_SLIDER_H
