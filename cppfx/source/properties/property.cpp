#include "../../include/CPPFX/properties/property.hpp"

using namespace CPPFX;

const std::string& Property::GetFxID() const {
    return fxID;
}

std::string Property::Prefix() const {
    return owner ? owner->GetFxID() + " " + owner->GetID() + " in " : "";
}
