#ifndef CPPFX_SHAPE_H
#define CPPFX_SHAPE_H

#include <string>  // for string

#include "../base_item.hpp"

/**
 *  @file
 *  @brief Contains Shape.
 */

namespace CPPFX {

/**
 *  @class Shape
 *  @brief Base for simple shapes.
 *  @details Made to wrap over raylib's Draw{Shape} functions. Has border.
 */
class Shape : public virtual Item {
public:

    /**
     *  @brief Calculates area.
     *  @returns Area of the shape.
     */
    virtual float CalculateMyArea() const = 0;
    void DoFocusAction(float dt) override; ///< does nothing

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

protected:
    /**
     *  @brief Constructor for derived shapes.
     *  @param i fxID of the new item
     */
    explicit Shape(const std::string& i) : Item(i) {}
};

}

#endif // CPPFX_SHAPE_H
