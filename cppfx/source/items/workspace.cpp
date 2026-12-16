#include "../../include/CPPFX/items/workspace.hpp"

using namespace CPPFX;

void Workspace::SetPositionsOfItems() {
    for (auto& item : ItemsInDrawingOrder) {
        if (item->GetX() < this->xAnchor) {
            item->SetX(this->xAnchor);
        } else if (item->GetX() > this->xAnchor + this->width) {
            item->SetX(this->xAnchor + this->width - item->GetWidth());
        }
        if (item->GetY() < this->yAnchor) {
            item->SetY(this->yAnchor);
        } else if (item->GetY() > this->yAnchor + this->height) {
            item->SetY(this->yAnchor + this->height - item->GetHeight());
        }
        OrderIfContainer(item);
    }
}

std::string Workspace::GetClassID() {
    return "Workspace";
}
