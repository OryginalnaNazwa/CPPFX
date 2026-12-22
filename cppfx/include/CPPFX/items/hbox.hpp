#ifndef CPPFX_HBOX_H
#define CPPFX_HBOX_H

#include <string>  // for string

#include "../base_item.hpp"
#include "../bases/box.hpp"

/**
 *  @file
 *  @brief Contains HBox.
 */

namespace CPPFX {

/**
 *  @class HBox
 *  @brief A container for displaying the items in a horizontal line.
 *  @details Width automatically increases with items.
 */
class HBox : public Box {
public:

    HBox() : Item("HBox"), Box("HBox", 200.0f, 100.0f) {}

    void SetPositionsOfItems() override;
    /**
     *  @see Item::GetTotalWidth
     *  @details Width, or the children's total width if that's greater. Doesn't count border.
     */
    float GetTotalWidth() const override;

    float GetChildrenTotalLength() const override;
    float GetItemsTotalWidth() const; ///< same as GetChildrenTotalLength

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();
};

}

#endif // CPPFX_HBOX_H
