#include "../../include/CPPFX/items/hbox.hpp"
#include <algorithm>  // for max

using namespace CPPFX;

void HBox::SetPositionsOfItems() {
    if (ItemsInDrawingOrder.empty()) return;

    // nested containers arrange first, so they're measured at their real size
    for (auto* item : ItemsInDrawingOrder) {
        OrderImmediatelyIfContainer(item);
    }

    const float rowWidth = GetChildrenTotalLength();
    float tallest = 0.0f;
    for (const auto* item : ItemsInDrawingOrder) {
        tallest = std::max(tallest, item->GetTotalHeight());
    }

    // content bigger than the box aligns as if the box already fit it - ExpandToChildren grows it after
    const float boxWidth  = std::max(width, rowWidth);
    const float boxHeight = std::max(height, tallest);

    float currentX = alignment.GetAlignedX(xAnchor, rowWidth, boxWidth);
    for (auto* item : ItemsInDrawingOrder) {
        item->SetX(currentX);
        item->SetY(alignment.GetAlignedY(yAnchor, item->GetTotalHeight(), boxHeight));
        currentX += item->GetTotalWidth() + padding;
    }
    ExpandToChildren();
}

float HBox::GetTotalWidth() const {
    float widthSum = GetChildrenTotalLength();
    if (width > widthSum) {
        return width;
    }
    return widthSum;
}

float HBox::GetChildrenTotalLength() const {
    if (ItemsInDrawingOrder.empty()) return 0.0f;
    float widthSum = 0.0f;
    for (const auto& child : ItemsInDrawingOrder) {
        widthSum += child->GetTotalWidth();
    }
    return widthSum + (padding * (float)(ItemsInDrawingOrder.size() - 1));
}

float HBox::GetItemsTotalWidth() const {
    return GetChildrenTotalLength();
}

std::string HBox::GetClassID() {
    return "HBox";
}
