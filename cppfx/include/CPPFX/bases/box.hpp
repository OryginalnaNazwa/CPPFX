#ifndef CPPFX_BOX_H
#define CPPFX_BOX_H

#include <string>  // for string

#include "../mixins/padded.hpp"
#include "container.hpp"

/**
 *  @file
 *  @brief Contains Box.
 */

namespace CPPFX {

/**
 *  @class Box
 *  @brief Base for VBox and HBox.
 *  @details Adds padding; changing it flags rearrangement.
 */
class Box : public Container, public virtual Padded {
public:

    /**
     *  @brief Sets padding.
     *  @details Flags for rearrangement.
     *  @param value new padding value
     *  @throws std::invalid_argument if the padding is negative
     */
    void SetPadding(float value) override;

    /**
     *  @brief Sums the children's total lengths along the box's axis.
     *  @returns The sum, plus padding between children. 0 if there are none.
     */
    virtual float GetChildrenTotalLength() const = 0;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

protected:
    /**
     *  @brief Constructor for derived boxes.
     *  @param i fxID of the new item
     */
    explicit Box(const std::string& i) : Container(i) {}
    /**
     *  @brief Constructor for derived boxes with different dimensions than the default ones.
     *  @param i fxID of the new item
     *  @param w width
     *  @param h height
     */
    Box(const std::string& i, float w, float h) : Container(i, w, h) {}
};

}

#endif // CPPFX_BOX_H
