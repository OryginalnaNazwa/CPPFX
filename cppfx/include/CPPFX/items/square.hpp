#ifndef CPPFX_SQUARE_H
#define CPPFX_SQUARE_H

#include <string>  // for string

#include "../base_item.hpp"
#include "../bases/shape.hpp"

/**
 *  @file
 *  @brief Contains Square.
 */

namespace CPPFX {

/**
 *  @class Square
 *  @brief Equal sides.
 *  @details Uses only width, height follows it.
 */
class Square : public Shape {
public:

    Square() : Item("Square"), Shape("Square") {height = width;}

    void DrawMyself() const override;

    float CalculateMyArea() const override; ///< width * width

    void SetWidth(float value) override; ///< also sets height
    void SetHeight(float value) override; ///< sets width, and height with it
    float GetHeight() const override; ///< returns width
    float GetTotalHeight() const override; ///< returns total width

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();
};

}

#endif // CPPFX_SQUARE_H
