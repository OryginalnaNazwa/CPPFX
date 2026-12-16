#include "../../include/CPPFX/properties/callback.hpp"

using namespace CPPFX;

void Callback::Arm() {
    if (!IsSet()) return;
    armed = true;
}

void Callback::Disarm() {
    armed = false;
}

bool Callback::IsArmed() const {
    return armed;
}

void Callback::Do() {
    if (!IsArmed()) return;
    Disarm();
    if (IsSet()) {
       Execute();
    }
}

void Callback::Execute() {
    auto fn = slot; // in case callback deletes itself
    fn();
}

void Callback::Clear() {
    Disarm();
    slot = nullptr;
}

void Callback::Set(const std::function<void()>& func) {
    slot = func;
}

std::function<void()> Callback::Get() const {
    return slot;
}

bool Callback::IsSet() const {
    if (slot) {
        return true;
    }
    return false;
}

void Callback::SetID(const std::string& ID) {
    this->ID = ID;
}

const std::string& Callback::GetID() const {
    return ID;
}
