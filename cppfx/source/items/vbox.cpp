#include "../../include/CPPFX/items/vbox.hpp"
#include <algorithm>  // for max

using namespace CPPFX;

void VBox::SetPositionsOfItems() {
    if (ItemsInDrawingOrder.empty()) return;

    // nested containers arrange first, so they're measured at their real size
    for (auto* item : ItemsInDrawingOrder) {
        OrderImmediatelyIfContainer(item);
    }

    const float stackHeight = GetChildrenTotalLength();
    float widest = 0.0f;
    for (const auto* item : ItemsInDrawingOrder) {
        widest = std::max(widest, item->GetTotalWidth());
    }

    // content bigger than the box aligns as if the box already fit it - ExpandToChildren grows it after
    const float boxWidth  = std::max(width, widest);
    const float boxHeight = std::max(height, stackHeight);

    float currentY = alignment.GetAlignedY(yAnchor, stackHeight, boxHeight);
    for (auto* item : ItemsInDrawingOrder) {
        item->SetX(alignment.GetAlignedX(xAnchor, item->GetTotalWidth(), boxWidth));
        item->SetY(currentY);
        currentY += item->GetTotalHeight() + padding;
    }
    ExpandToChildren();
}

float VBox::GetTotalHeight() const {
    float heightSum = GetChildrenTotalLength();
    if (height > heightSum) {
        return height;
    }
    return heightSum;
}

float VBox::GetChildrenTotalLength() const {
    if (ItemsInDrawingOrder.empty()) return 0.0f;
    float heightSum = 0.0f;
    for (const auto& child : ItemsInDrawingOrder) {
        heightSum += child->GetTotalHeight();
    }
    return heightSum + (padding * (float)(ItemsInDrawingOrder.size() - 1));
}

float VBox::GetItemsTotalHeight() const {
    return GetChildrenTotalLength();
}

std::string VBox::GetClassID() {
    return "VBox";
}
