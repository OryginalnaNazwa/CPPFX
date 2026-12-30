#include "../../include/CPPFX/items/anchor_pane.hpp"
#include <limits>  // for numeric_limits

using namespace CPPFX;

void AnchorPane::SetPositionsOfItems() {
    float maxX = std::numeric_limits<float>::lowest(), maxY = std::numeric_limits<float>::lowest();
    for (auto& item : ItemsInDrawingOrder) {
        item->SetX(item->GetX() + xAnchor - previousX);
        item->SetY(item->GetY() + yAnchor - previousY);
        //item->SetWidth(item->GetWidth() + previousWidth - width); //TODO resizing items (toggable by a flag)
        //item->SetHeight(item->GetHeight() + previousHeight - height);
        if (item->GetY() + item->GetHeight() > maxY) maxY = item->GetY() + item->GetHeight();
        if (item->GetX() + item->GetWidth() > maxX) maxX = item->GetX() + item->GetWidth();
        OrderIfContainer(item);
    }
    if (maxX > xAnchor + width) {
        width = maxX - xAnchor;
        if (width != previousWidth) onResize.Arm();
        previousWidth = width;
    }
    if (maxY > yAnchor + height) {
        height = maxY - yAnchor;
        if (height != previousHeight) onResize.Arm();
        previousHeight = height;
    }
    previousX = xAnchor;
    previousY = yAnchor;
    needsOrdering = false;
}

void AnchorPane::SetX(float x) {
    previousX = xAnchor;
    Container::SetX(x);
}

void AnchorPane::SetY(float y) {
    previousY = yAnchor;
    Container::SetY(y);
}

void AnchorPane::SetWidth(float value) {
    previousWidth = width;
    Container::SetWidth(value);
}

void AnchorPane::SetHeight(float value) {
    previousHeight = height;
    Container::SetHeight(value);
}

std::string AnchorPane::GetClassID() {
    return "AnchorPane";
}
