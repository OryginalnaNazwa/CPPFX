#ifndef CPPFX_ANCHOR_PANE_H
#define CPPFX_ANCHOR_PANE_H

#include <string>  // for string

#include "../base_item.hpp"
#include "../bases/container.hpp"

/**
 *  @file
 *  @brief Contains AnchorPane.
 */

namespace CPPFX {

/**
 *  @class AnchorPane
 *  @brief A container keeping its children in the same relative positions to it after moving and changing dimensions.
 */
class AnchorPane : public Container {
public:

    AnchorPane() : Item("AnchorPane", 500.0f, 500.0f), Container("AnchorPane", 500.0f, 500.0f) {}

    void SetPositionsOfItems() override;

    /**
     *  @see Item::SetX
     *  @details Saves previous x
     */
    void SetX(float x) override;
    /**
     *  @see Item::SetY
     *  @details Saves previous y
     */
    void SetY(float y) override;
    /**
     *  @see Item::SetWidth
     *  @details Saves previous width
     */
    void SetWidth(float value) override;
    /**
     *  @see Item::SetHeight
     *  @details Saves previous height
     */
    void SetHeight(float value) override;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

private:
    // used for recalculating positions of children when pane moves or reshapes.
    float previousX = 0.0f; ///< x the children were last arranged for
    float previousY = 0.0f; ///< y the children were last arranged for
    float previousWidth = 500.0f; ///< width before the last change
    float previousHeight = 500.0f; ///< height before the last change
};

}

#endif // CPPFX_ANCHOR_PANE_H
