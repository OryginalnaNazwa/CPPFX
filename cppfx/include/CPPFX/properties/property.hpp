#ifndef CPPFX_PROPERTY_H
#define CPPFX_PROPERTY_H

#include <string>    // for string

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

    /**
     *  @param i property type
     *  @param o item this property belongs to, nullptr if none
     *  @param id name of this property in the item, used in error messages
     */
    explicit Property(const std::string& i, Item* o = nullptr, const std::string& id = "") : fxID(i), ID(id), owner(o) {}

    Property(const Property& other) : fxID(other.fxID), ID(other.ID), owner(nullptr) {} ///< copies the settings, without an owner
    Property& operator=(const Property&) { return *this; } ///< copies the settings, but keeps its own ID and owner
    bool operator==(const Property&) const { return true; } ///< properties compare by their settings, not by ID or owner

    virtual ~Property() = default;

    /**
     *  @brief Returns name of the property.
     *  @returns Name of the property.
     */
    const std::string& GetFxID() const;

    /**
     *  @brief Sets the property's name.
     *  @details Only used in error messages.
     */
    void SetID(const std::string& ID);
    /**
     *  @brief Returns the property's name.
     *  @returns Name of the property in its item.
     */
    const std::string& GetID() const;

protected:
    std::string fxID; ///< internal use ID
    std::string ID; ///< name in the item, for error messages
    Item* owner; ///< item this property belongs to

    std::string Prefix() const; ///< "In ItemFxID itemID in PropertyFxID propertyID: "
    std::string MemberID(const std::string& name) const; ///< ID for a property held by this one, e.g. "font.colour"
};

}

#endif // CPPFX_PROPERTY_H
