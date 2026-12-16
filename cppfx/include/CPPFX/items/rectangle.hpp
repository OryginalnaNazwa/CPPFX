#ifndef CPPFX_RECTANGLE_H
#define CPPFX_RECTANGLE_H

#include <string>  // for string

#include "../base_item.hpp"
#include "../bases/shape.hpp"

/**
 *  @file
 *  @brief Contains Rectangle.
 */

namespace CPPFX {

/**
 *  @class Rectangle
 *  @brief Rectangle shape.
 *  @details Clashes with raylib's Rectangle under using namespace CPPFX - write CPPFX::Rectangle.
 */
class Rectangle : public Shape {
public:

    Rectangle() : Item("Rectangle"), Shape("Rectangle") {}

    void DrawMyself() const override;

    float CalculateMyArea() const override; ///< width * height

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();
};

}

#endif // CPPFX_RECTANGLE_H
