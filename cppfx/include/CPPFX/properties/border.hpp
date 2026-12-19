#ifndef CPPFX_BORDER_H
#define CPPFX_BORDER_H

#include <functional>  // for function
#include <raylib.h>

#include "property.hpp"

/**
 *  @file
 *  @brief Contains Border.
 */

namespace CPPFX {

/**
 *  @class Border
 *  @brief The outline around an item.
 *  @details Draws outside the item, thickness radiating outwards, rather than into the item by default. Allows overriding default behaviour by a lambda.
 */
class Border : public Property {
public:
    Colour colour;

    /**
     *  @brief Default constructor.
     *  @details Sets colour to black and thickness to 0, turning off border by default in all items.
     */
    Border() : Property("Border"), thickness(0), drawMyself(nullptr) { colour.SetColour(BLACK); }
    explicit Border(Item* owner = nullptr) : Property("Border", owner), thickness(0), drawMyself(nullptr) { colour.SetColour(BLACK); }

    /**
     * @brief Sets the thickness value.
     * @param thickness new thickness value.
     * @throws std::invalid_argument If thickness is negative.
     */
    void SetThickness(float thickness);
    /**
     *  @brief Gets thickness.
     *  @returns thickness value.
     */
    float GetThickness() const;

    /**
     *  @brief Sets drawing method to one specified.
     *  @param drawMyself how the border should draw itself around an item. Takes in the border itself
     *         (for thickness and colour), and item's top-left corner and dimensions.
     *  @note Only called when thickness is greater than 0, so set the thickness too.
     */
    void SetDrawingMethod(const std::function<void(const Border& border, float x, float y, float width, float height)>& drawMyself);
    /**
     *  @brief Sets custom drawing method to null.
     *  @details Goes back to default drawing method.
     *  @see Border::DrawMyself for default drawing method.
     */
    void RemoveDrawingMethod();

    /**
     *  @brief Draws border around an item.
     *  @details Default border draws around and outwards an item, i.e. x - thickness is the end point of border. Draws only when thickness is greater than 0.
     *  @param x item's x coordinate
     *  @param y item's y coordinate
     *  @param width item's width
     *  @param height item's height
     */
    void DrawMyself(float x, float y, float width, float height) const;

private:
    float thickness; ///< thickness of the border, radiating outward
    std::function<void(const Border& border, float x, float y, float width, float height)> drawMyself; ///< drawing method
};

}

#endif // CPPFX_BORDER_H
