#include "../../include/CPPFX/items/label.hpp"

using namespace CPPFX;

void Label::DrawMyself() const {
    border.DrawMyself(xAnchor, yAnchor, width, height);
    DrawRectangleRec(::Rectangle{xAnchor, yAnchor, width, height}, colour.GetColour());
    if (!IsTextEmpty()) {
        DrawAlignedText(alignment);
    }
}

void Label::DoFocusAction(float /*dt*/) {
    Defocus();
}

std::string Label::GetClassID() {
    return "Label";
}

void Label::GetProperties(std::vector<Property*>& out) {
    TextItem::GetProperties(out);
    out.insert(out.end(), {&alignment});
}
