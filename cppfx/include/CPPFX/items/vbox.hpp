#ifndef CPPFX_VBOX_H
#define CPPFX_VBOX_H

#include <string>  // for string

#include "../base_item.hpp"
#include "../bases/box.hpp"

/**
 *  @file
 *  @brief Contains VBox.
 */

namespace CPPFX {

/**
 *  @class VBox
 *  @brief A container for displaying the items in a vertical column.
 *  @details Height automatically increases with items.
 */
class VBox : public Box {
public:

    VBox() : Item("VBox"), Box("VBox", 100.0f, 200.0f) {}

    void SetPositionsOfItems() override;
    /**
     *  @see Item::GetTotalHeight
     *  @details Height, or the children's total height if that's greater. Doesn't count border.
     */
    float GetTotalHeight() const override;

    float GetChildrenTotalLength() const override;
    float GetItemsTotalHeight() const; ///< same as GetChildrenTotalLength

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();
};

}

#endif // CPPFX_VBOX_H
