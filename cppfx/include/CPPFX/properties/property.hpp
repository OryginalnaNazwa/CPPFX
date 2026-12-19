#ifndef CPPFX_PROPERTY_H
#define CPPFX_PROPERTY_H

#include <string>    // for string
#include <raylib.h>

#include "colour.hpp"

/**
 *  @file
 *  @brief Contains Property.
 */

namespace CPPFX {

class Item;

/**
 *  @class Property
 *  @brief Base for other properties.
 */
class Property {
public:

    explicit Property(const std::string& i, Item* o = nullptr) : fxID(i), owner(o) {}

    Property(const Property& other) : fxID(other.GetFxID()), owner(nullptr) {}
    Property& operator=(const Property&) { return *this; } ///< copies the settings, but keeps its own owner

    virtual ~Property() = default;

    /**
     *  @brief Returns name of the property.
     *  @returns Name of the property.
     */
    const std::string& GetFxID() const;

protected:
    std::string fxID; ///< internal use ID
    Item* owner; ///< item this property belongs to

    std::string Prefix() const;
};

}

#endif // CPPFX_PROPERTY_H
