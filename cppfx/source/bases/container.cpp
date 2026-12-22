#include "../../include/CPPFX/bases/container.hpp"
#include "../../include/CPPFX/macros.hpp"
#include <algorithm>  // for remove_if
#include <limits>     // for numeric_limits
#include <stdexcept>  // for invalid_argument, out_of_range

using namespace CPPFX;

void Container::DrawMyself() const {
    DrawRectangleRec(::Rectangle{xAnchor, yAnchor, width, height}, colour.GetColour());
    border.DrawMyself(xAnchor, yAnchor, width, height);
}

void Container::DoPassiveAction(float /*dt*/) {
    if (needsOrdering) {
        SetPositionsOfItems();
        needsOrdering = false; // needs to be here, SetPositionsOfItems is fully virtual.
    }
}

void Container::DoFocusAction(float /*dt*/) {
    Defocus();
    return;
}

void Container::AddItem(Item* item) {
    if (!item) {
        CPPFX_THROW(std::invalid_argument, "Null pointer - cannot add item.");
    }
    if (!IsIDTaken(item->GetID())) {
        Items.insert({item->GetID(), item});
        ItemsInDrawingOrder.push_back(item);
    } else {
        CPPFX_THROW(std::invalid_argument, "Item already in container - cannot add item.");
    }
    needsOrdering = true;
}

void Container::RemoveItem(const std::string& ID) {
    if (IsIDTaken(ID)) {
        ItemsInDrawingOrder.erase(std::remove_if(ItemsInDrawingOrder.begin(), ItemsInDrawingOrder.end(),[&ID](const Item* item) { return item->GetID() == ID; }),ItemsInDrawingOrder.end());
        Items.erase(ID);
    } else {
        CPPFX_THROW(std::out_of_range, "Item is not in container - cannot remove item.");
    }
    needsOrdering = true;
}

void Container::RemoveItem(const Item* item) {
    if (item) {
        if (IsIDTaken(item->GetID())) {
            ItemsInDrawingOrder.erase(std::remove_if(ItemsInDrawingOrder.begin(), ItemsInDrawingOrder.end(),[&item](const Item* i) { return i->GetID() == item->GetID(); }),ItemsInDrawingOrder.end());
            Items.erase(item->GetID());
        } else {
            CPPFX_THROW(std::out_of_range, "Item " + item->GetID() + " is not in the container - cannot remove.");
        }
    } else CPPFX_THROW(std::invalid_argument, "Null pointer - cannot remove item.");
    needsOrdering = true;
}

void Container::SafeRemoveItem(const std::string& ID) {
    if (IsIDTaken(ID)) {
        ItemsInDrawingOrder.erase(std::remove_if(ItemsInDrawingOrder.begin(), ItemsInDrawingOrder.end(),
                                [&ID](const Item* item) { return item->GetID() == ID; }), ItemsInDrawingOrder.end());
        Items.erase(ID);
        needsOrdering = true;
    }
}

void Container::SafeRemoveItem(const Item* item) {
    if (item && IsIDTaken(item->GetID())) {
        ItemsInDrawingOrder.erase(std::remove_if(ItemsInDrawingOrder.begin(), ItemsInDrawingOrder.end(),
                                [&item](const Item* i) { return i->GetID() == item->GetID(); }), ItemsInDrawingOrder.end());
        Items.erase(item->GetID());
        needsOrdering = true;
    }
}

bool Container::IsIDTaken(const std::string& ID) const {
    return Items.contains(ID);
}

void Container::SetX(float x) {
    Item::SetX(x);
    needsOrdering = true;
}

void Container::SetY(float y) {
    Item::SetY(y);
    needsOrdering = true;
}

void Container::SetWidth(float value) {
    Item::SetWidth(value);
    needsOrdering = true;
}

void Container::SetHeight(float value) {
    Item::SetHeight(value);
    needsOrdering = true;
}

void Container::MakeInvisible() {
    Item::MakeInvisible();
    for (auto& [key, item] : Items) {
        item->MakeInvisible();
    }
}

void Container::MakeVisible() {
    Item::MakeVisible();
    for (auto& [key, item] : Items) {
        item->MakeVisible();
    }
}

void Container::SetVisible(bool flag) {
    Item::SetVisible(flag);
    for (auto& [key, item] : Items) {
        item->SetVisible(flag);
    }
}

void Container::MakeActive() {
    Item::MakeActive();
    for (auto& [key, item] : Items) {
        item->MakeActive();
    }
}

void Container::MakeInactive() {
    Item::MakeInactive();
    for (auto& [key, item] : Items) {
        item->MakeInactive();
    }
}

void Container::SetInactive(bool flag) {
    Item::SetInactive(flag);
    for (auto& [key, item] : Items) {
        item->SetInactive(flag);
    }
}

void Container::Show() {
    Item::Show();
    for (auto& [key, item] : Items) {
        item->Show();
    }
}

void Container::Hide() {
    Item::Hide();
    for (auto& [key, item] : Items) {
        item->Hide();
    }
}

void Container::ConsumeClicks() {
    Item::ConsumeClicks();
    for (auto& [key, item] : Items) {
        item->ConsumeClicks();
    }
}

void Container::LetClicksThrough() {
    Item::LetClicksThrough();
    for (auto& [key, item] : Items) {
        item->LetClicksThrough();
    }
}

void Container::SetToWorld() {
    Item::SetToWorld();
    for (auto& [key, item] : Items) {
        item->SetToWorld();
    }
}

void Container::SetToScreen() {
    Item::SetToScreen();
    for (auto& [key, item] : Items) {
        item->SetToScreen();
    }
}

void Container::Order() {
    needsOrdering = true;
}

void Container::DoNotOrder() {
    needsOrdering = false;
}

void Container::OrderIfContainer(Item* item) {
    if (auto container = dynamic_cast<Container*>(item)) {
        container->Order();
    }
}

void Container::OrderImmediatelyIfContainer(Item* item) {
    if (auto container = dynamic_cast<Container*>(item)) {
        container->SetPositionsOfItems();
    }
}

void Container::ExpandToChildren() {
    if (Items.empty()) return;

    float maxX = std::numeric_limits<float>::lowest(), maxY = std::numeric_limits<float>::lowest();
    for (const auto& [key, item] : Items) {
        if (item->GetX() + item->GetTotalWidth() > maxX) maxX = item->GetX() + item->GetTotalWidth();
        if (item->GetY() + item->GetTotalHeight() > maxY) maxY = item->GetY() + item->GetTotalHeight();
    }
    if (maxX > xAnchor + width) SetWidth(maxX - xAnchor);
    if (maxY > yAnchor + height) SetHeight(maxY - yAnchor);
}

void Container::FitToChildren() {
    if (Items.empty()) return;

    float maxX = std::numeric_limits<float>::lowest(), maxY = std::numeric_limits<float>::lowest();
    for (const auto& [key, item] : Items) {
        if (item->GetX() + item->GetTotalWidth() > maxX) maxX = item->GetX() + item->GetTotalWidth();
        if (item->GetY() + item->GetTotalHeight() > maxY) maxY = item->GetY() + item->GetTotalHeight();
    }
    SetWidth(maxX - xAnchor);
    SetHeight(maxY - yAnchor);
}

void Container::GetProperties(std::vector<Property*>& out) {
    Item::GetProperties(out);
    out.insert(out.end(), {&alignment});
}

std::string Container::GetClassID() {
    return "Container";
}
