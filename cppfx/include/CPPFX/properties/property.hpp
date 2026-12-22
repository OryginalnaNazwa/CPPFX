#ifndef CPPFX_PROPERTY_H
#define CPPFX_PROPERTY_H

#include <functional>  // for function
#include <string>      // for string
#include <vector>      // for vector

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
     *  @brief Constructor for derived properties.
     *  @param i property type
     *  @param o item this property belongs to, nullptr if none
     *  @param id name of this property in the item, used in error messages
     */
    explicit Property(const std::string& i, Item* o = nullptr, const std::string& id = "") : fxID(i), ID(id), owner(o) {}

    Property(const Property& other) : fxID(other.fxID), ID(other.ID) {} ///< copies the settings, without an owner
    Property& operator=(const Property&) { return *this; } ///< copies the settings, but keeps its own ID and owner

    virtual ~Property() = default;

    /**
     *  @brief Returns name of the property.
     *  @returns Name of the property.
     */
    const std::string& GetFxID() const;

    /**
     *  @brief Sets the property's name.
     *  @details Only used in error messages.
     *  @param ID new name
     */
    void SetID(const std::string& ID);
    /**
     *  @brief Returns the property's name.
     *  @returns Name of the property in its item.
     */
    const std::string& GetID() const;
    /**
     *  @brief Returns the item this property belongs to.
     *  @returns Pointer to the item, nullptr if the property has no owner.
     */
    Item* GetOwner() const;

    /**
     *  @brief Gets the list of the properties held by this one.
     *  @details Empty by default. For derived: call base, then push their own.
     *           Only one level deep - whatever walks the list recurses.
     *           Overrides (OverrideColour, OverrideFont) count as the property itself, not as holding one.
     *  @param out this will be the list
     */
    virtual void GetProperties(std::vector<Property*>& out);

protected:
    std::string fxID; ///< internal use ID
    std::string ID; ///< name in the item, for error messages
    Item* owner = nullptr; ///< item this property belongs to

    std::string Prefix() const; ///< "In ItemFxID itemID in PropertyFxID propertyID: "
    std::string MemberID(const std::string& name) const; ///< ID for a property held by this one, e.g. "font.colour"

    /**
     *  @brief Compares two std::functions as far as it can be done.
     *  @details Equal if both are empty, or hold the same plain function, or hold callables of the same type.
     *           Two copies of one lambda count as equal - their captures can't be compared.
     *  @returns true if equal
     */
    template <typename R, typename... Args>
    static bool IsSameFunction(const std::function<R(Args...)>& a, const std::function<R(Args...)>& b) {
        if (!a || !b) return !a && !b;
        if (a.target_type() != b.target_type()) return false;
        using Pointer = R (*)(Args...);
        if (const Pointer* pointer = a.template target<Pointer>()) return *pointer == *b.template target<Pointer>();
        return true;
    }
};

}

#endif // CPPFX_PROPERTY_H
