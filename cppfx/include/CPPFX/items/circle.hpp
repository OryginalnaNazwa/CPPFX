#ifndef CPPFX_CIRCLE_H
#define CPPFX_CIRCLE_H

#include <string>  // for string

#include "../base_item.hpp"
#include "../mixins/circular.hpp"
#include "../bases/shape.hpp"

/**
 *  @file
 *  @brief Contains Circle.
 */

namespace CPPFX {

/**
 *  @class Circle
 *  @brief Is a perfect circle.
 *  @details Composes Circular for x,y translation and radius.
 */
class Circle : public Shape, public virtual Circular {
public:

    Circle() : Item("Circle"), Shape("Circle") {}

    void DrawMyself() const override;

    float CalculateMyArea() const override; ///< uses raylib's PI definition. PI * (width/2)^2

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();
};

}

#endif // CPPFX_CIRCLE_H
