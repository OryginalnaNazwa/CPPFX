#ifndef CPPFX_NESTED_PROPERTY_H
#define CPPFX_NESTED_PROPERTY_H

/**
 *  @file
 *  @brief Contains NestedProperty.
 */

namespace CPPFX {

class Item;

/**
 *  @brief Base for properties nested inside a widget.
 *  @details Keeps a pointer to the owning item, e.g. for error messages.
 */
struct NestedProperty {
    explicit NestedProperty(Item* o) : owner(o) {}

    NestedProperty(const NestedProperty&) = delete;
    NestedProperty& operator=(const NestedProperty&) { return *this; } ///< copies the settings, but keeps its own owner

protected:
    Item* owner; ///< item this property belongs to
};

}

#endif // CPPFX_NESTED_PROPERTY_H
