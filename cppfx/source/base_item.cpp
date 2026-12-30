#include "../include/CPPFX/base_item.hpp"

#include <algorithm>  // for any_of
#include <stdexcept>  // for invalid_argument
#include <utility>    // for swap

using namespace CPPFX;

// --- Actions ---

bool Item::WasIClicked(Vector2 mousePosition) const {
    float xClick = mousePosition.x, yClick = mousePosition.y;
    if (xClick >= xAnchor && xClick <= (xAnchor + width) && yClick >= yAnchor && yClick <= (yAnchor + height) ) {
        return true;
    }
    return false;
}

void Item::DoPassiveAction(float /*dt*/) {
    return;
}

void Item::DoHoverAction(float /*dt*/, const Vector2 /*mousePosition*/) {
    return;
}

void Item::DoFocusAction(float dt, Vector2 /*mousePosition*/) {
    return DoFocusAction(dt);
}

// --- Focus ---

void Item::Focus() {
    if (!focused) onFocus.Arm();
    focused = true;
}

void Item::Defocus() {
    focused = false;
}

bool Item::IsFocused() const {
    return focused;
}

// --- Hover ---

void Item::Hover() {
    if (!hovered) onHover.Arm();
    hovered = true;
}

void Item::Dehover() {
    if (hovered) onDehover.Arm();
    hovered = false;
}

bool Item::IsHovered() const {
    return hovered;
}

void Item::SwapHoverColour() {
    std::swap(colour, hoveredColour);
}

void Item::SetHoverCallbacksToSwap() {
    onHover.Set([this](){ SwapHoverColour(); });
    onDehover.Set([this](){ SwapHoverColour(); });
    if (hovered) SwapHoverColour();
}

// --- Activity and visibility ---

void Item::MakeInactive() {
    inactive = true;
}

void Item::MakeActive() {
    inactive = false;
}

void Item::SetInactive(bool flag) {
    inactive = flag;
}

void Item::MakeInvisible() {
    visible = false;
}

void Item::MakeVisible() {
    visible = true;
}

void Item::SetVisible(bool flag) {
    visible = flag;
}

void Item::Hide() {
    MakeInvisible();
    MakeInactive();
}

void Item::Show() {
    MakeActive();
    MakeVisible();
}

// --- Coordinate system ---

void Item::SetToWorld() {
    screenBased = false;
}

void Item::SetToScreen() {
    screenBased = true;
}

// --- Letting clicks through ---

void Item::ConsumeClicks() {
    eatsClick = true;
}

void Item::LetClicksThrough() {
    eatsClick = false;
}

// --- Position ---

void Item::SetX(float x) {
    if (xAnchor != x) onMove.Arm();
    xAnchor = x;
}

void Item::SetY(float y) {
    if (yAnchor != y) onMove.Arm();
    yAnchor = y;
}

void Item::SetXY(float xy) {
    SetX(xy);
    SetY(xy);
}

void Item::SetXY(float x, float y) {
    SetX(x);
    SetY(y);
}

void Item::SetXY(Vector2 xy) {
    SetX(xy.x);
    SetY(xy.y);
}

float Item::GetX() const {
    return xAnchor;
}

float Item::GetY() const {
    return yAnchor;
}

Vector2 Item::GetXY() const {
    return {GetX(), GetY()};
}

// --- Dimensions ---

void Item::SetHeight(float value) {
    if (value < 0.0f) {
        CPPFX_THROW(std::invalid_argument, "Negative height.");
    }
    if (value != height) onResize.Arm();
    height = value;
}

void Item::SetWidth(float value) {
    if (value < 0.0f) {
        CPPFX_THROW(std::invalid_argument, "Negative width.");
    }
    if (value != width) onResize.Arm();
    width = value;
}

void Item::SetDimensions(float width, float height) {
    SetWidth(width);
    SetHeight(height);
}

void Item::SetDimensions(Vector2 dimensions) {
    SetWidth(dimensions.x);
    SetHeight(dimensions.y);
}

void Item::SetDimensions(float value) {
    SetWidth(value);
    SetHeight(value);
}

float Item::GetHeight() const {
    return height;
}

float Item::GetTotalHeight() const {
    return height + (2.0f * border.GetThickness());
}

float Item::GetWidth() const {
    return width;
}

float Item::GetTotalWidth() const {
    return width + (2.0f * border.GetThickness());
}

// --- Priority ---

void Item::SetPriority(int value) {
    if (value < 0) {
        CPPFX_THROW(std::invalid_argument, "Negative priority.");
    }
    priority = (size_t)(value);
}

void Item::MoveUpPriority() {
    if (priority > (size_t)(0)) {
        priority--;
    }
}

void Item::MoveDownPriority() {
    priority++;
}

// --- Callbacks ---

bool Item::HasArmedCallbacks() {
    return std::ranges::any_of(Callbacks(), [](const Callback* c) { return c->IsArmed(); });
}

void Item::DoCallbacks() {
    const std::vector<Callback*> callbacks = Callbacks(); // copy: a callback may change the list
    for (Callback* cb : callbacks) cb->Do();
}

void Item::DisarmCallbacks() {
    for (Callback* cb : Callbacks()) cb->Disarm();
}

// --- Properties and parts ---

void Item::GetProperties(std::vector<Property*>& out) {
    out.insert(out.end(), {&colour, &hoveredColour, &border});
}

void Item::GetParts(std::vector<Item*>& /*out*/) {}

// --- Identification ---

const std::string& Item::GetID() const {
    return ID;
}

const std::string& Item::GetFxID() const {
    return fxID;
}

std::string Item::GetClassID() {
    return "Item";
}

void Item::GetCallbacks(std::vector<Callback*>& out) {
    out.insert(out.end(), {&onClick, &onMove, &onChange, &onFocus, &onResize, &onHover, &onDehover});
}

const std::vector<Callback*>& Item::Callbacks() {
    if (callbackCacheDirty) {
        callbackCache.clear();
        GetCallbacks(callbackCache);
        callbackCacheDirty = false;
    }
    return callbackCache;
}

void Item::SetID(const std::string& id) {
    if (id.empty()) {
        CPPFX_THROW(std::invalid_argument, "New ID would be empty.");
    }
    ID = id;
}

// --- First frame ---

bool Item::IsFresh() const {
    return fresh;
}

void Item::MakeOld() {
    fresh = false;
}

// --- Error messages ---

std::string Item::Describe() const {
    return fxID + (ID.empty() ? "" : " " + ID);
}

std::string Item::Prefix() const {
    return "In " + Describe() + ": ";
}
