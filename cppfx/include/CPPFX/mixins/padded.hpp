#ifndef CPPFX_PADDED_H
#define CPPFX_PADDED_H

#include "../base_item.hpp"

/**
 *  @file
 *  @brief Contains Padded.
 */

namespace CPPFX {

/**
 *  @class Padded
 *  @brief Gives the padding functionality, used for spacing children inside an item.
 */
class Padded : public virtual Item { // this doesn't need to be derived from Item - should be for simplicity, or decide per mixin?
public:

    /**
     *  @brief Sets padding.
     *  @param value new padding value
     *  @throws std::invalid_argument if the padding is negative
     */
    virtual void SetPadding(float value);
    /**
     *  @brief Gets padding.
     *  @returns padding
     */
    float GetPadding() const;

protected:
    /**
     *  @brief Default padding is 10.
     */
    Padded() : Item(), padding(10.0f) {}
    ~Padded() = default;

    float padding; ///< distance between children
};

}

#endif // CPPFX_PADDED_H
