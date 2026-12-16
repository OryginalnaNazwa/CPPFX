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

/**
 *  @class Property
 *  @brief Base for other properties.
 *  @details Holds the property's colour and its name.
 */
class Property {
public:
    Colour colour;

    explicit Property(const std::string& i) : fxID(i) {}
    Property(const std::string& i, Color colour) : colour(colour), fxID(i)  {}
    Property(const std::string& i, const std::string& colour) : colour(colour), fxID(i) {}

    virtual ~Property() = default;

    /**
     *  @brief Returns name of the property.
     *  @returns Name of the property.
     */
    const std::string& GetFxID() const;

protected:
    std::string fxID; ///< internal use ID

};

}

#endif // CPPFX_PROPERTY_H
