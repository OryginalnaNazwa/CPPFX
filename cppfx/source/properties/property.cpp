#include "../../include/CPPFX/properties/property.hpp"
#include "../../include/CPPFX/base_item.hpp"

using namespace CPPFX;

const std::string& Property::GetFxID() const {
    return fxID;
}

void Property::SetID(const std::string& ID) {
    this->ID = ID;
}

const std::string& Property::GetID() const {
    return ID;
}

Item* Property::GetOwner() const {
    return owner;
}

void Property::GetProperties(std::vector<Property*>& /*out*/) {}

std::string Property::Prefix() const {
    std::string prefix = "In ";
    if (owner) prefix += owner->Describe() + " in ";
    prefix += fxID;
    if (!ID.empty()) prefix += " " + ID;
    return prefix + ": ";
}

std::string Property::MemberID(const std::string& name) const {
    return ID.empty() ? name : ID + "." + name;
}
