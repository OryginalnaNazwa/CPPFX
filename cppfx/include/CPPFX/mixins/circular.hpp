#ifndef CPPFX_CIRCULAR_H
#define CPPFX_CIRCULAR_H

#include <raylib.h>

#include "../base_item.hpp"
#include "../properties/border.hpp"

/**
 *  @file
 *  @brief Contains Circular.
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
        border.SetDrawingMethod([](const Border& b, float x, float y, float width, float){
            const float radius = width / 2.0f;
            DrawRing({x + radius, y + radius}, radius, radius + b.GetThickness(), 0.0f, 360.0f, 0, b.colour.GetColour());
        });
    }
    ~Circular() = default;

    bool xyIsCentre; ///< whether the x,y coordinates represent the centre of the circle or the top-left corner
};

}

#endif // CPPFX_CIRCULAR_H
