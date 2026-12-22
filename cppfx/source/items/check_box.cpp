#include "../../include/CPPFX/items/check_box.hpp"
#include "../../include/CPPFX/macros.hpp"
#include <algorithm>      // for max, transform
#include <cctype>         // for toupper
#include <stdexcept>      // for invalid_argument
#include <unordered_map>  // for unordered_map

using namespace CPPFX;

void CheckBox::DrawMyself() const {
    if (shape != CheckBox::RADIO) {
        if (!pressed) {
            DrawRectangleRec(::Rectangle{xAnchor, yAnchor, width, height}, colour.GetColour());
        } else DrawRectangleRec(::Rectangle{xAnchor, yAnchor, width, height}, pressedColour.GetColour());
    } else {
        DrawCircleV(Vector2{xAnchor + (width / 2.0f), yAnchor + (height / 2.0f)}, width / 2.0f, colour.GetColour());
    }

    const Layout layout = CalculateLayout();
    if (!IsTextEmpty()) {
        DrawAlignedText(layout.position, GetText(), font,
                        layout.label.x, layout.label.y, layout.label.width, layout.label.height);
    }
    border.DrawMyself(layout.frame.x, layout.frame.y, layout.frame.width, layout.frame.height);
    clickBorder.DrawMyself(xAnchor, yAnchor, width, height);

    if (pressed) { // draws shapes. Eyeballed numeric values, but looks good. Can stay.
        if (shape == CheckBox::X) {
            DrawLineEx({xAnchor + (width * 0.1f), yAnchor + (height * 0.1f)}, {xAnchor + (0.9f * width), yAnchor + (0.9f * height)}, width / 10.0f, colour.GetColour());
            DrawLineEx({xAnchor + (width * 0.1f), yAnchor + (0.9f * height)}, {xAnchor + (0.9f * width), yAnchor + (0.1f * height)}, width / 10.0f, colour.GetColour());
        } else if (shape == CheckBox::TICK) {
            DrawLineEx({xAnchor + (width * 0.1f), yAnchor + (height * 0.5f)}, {xAnchor + (width * 0.4f), yAnchor + (height * 0.85f)}, width / 10.0f, colour.GetColour());
            DrawLineEx({xAnchor + (width * 0.4f), yAnchor + (height * 0.85f)}, {xAnchor + (width * 0.9f), yAnchor + (height * 0.15f)}, width / 10.0f, colour.GetColour());
        } else if (shape == CheckBox::O) {
            DrawRing({xAnchor + (width / 2.0f), yAnchor + (height / 2.0f)}, 0.8f * (width / 2.0f), 0.9f * width / 2.0f, 0.0f, 360.0f, 32, colour.GetColour());
        } else if (shape == CheckBox::RADIO) {
            DrawCircleV(Vector2{xAnchor + (width / 2.0f), yAnchor + (height / 2.0f)}, width / 4.0f, pressedColour.GetColour());
        }
    }
}

CheckBox::Layout CheckBox::CalculateLayout() const {
    const float t = clickBorder.GetThickness();
    Layout l{};

    if (IsTextEmpty()) {
        // no label - the frame wraps only the box and its click border
        l.position = Alignment::Alignments::RIGHT;
        l.frame    = { xAnchor - t, yAnchor - t, width + (2.0f * t), height + (2.0f * t) };
        return l;
    }

    const Vector2 ink = font.GetInkSize(GetText());
    const float gap   = textMargin + labelMargin;

    // beside is the most common case; corners go beside, degenerate case of CENTRE falls back to right
    const bool beside = alignment.IsLeftAlignment() || alignment.IsRightAlignment()
                     || alignment.GetAlignment() == Alignment::Alignments::CENTRE;
    if (beside) {
        // label sits beside the box, so the taller of the two sets the height
        const bool left = alignment.IsLeftAlignment();
        l.position     = left ? Alignment::Alignments::LEFT : Alignment::Alignments::RIGHT;
        l.label        = { left ? xAnchor - gap - ink.x : xAnchor + width + gap, yAnchor, ink.x, height };
        l.frame.width  = width + (2.0f * textMargin) + labelMargin + ink.x + t;
        l.frame.height = std::max(height + (2.0f * t), ink.y + (2.0f * textMargin));
        l.frame.x      = left ? xAnchor - (2.0f * textMargin) - labelMargin - ink.x : xAnchor - t;
        l.frame.y      = yAnchor - ((l.frame.height - height) / 2.0f);
    } else {
        // top and bottom differ only in whether the label sits above the box
        const bool top = alignment.IsTopAlignment();
        l.position     = top ? Alignment::Alignments::ABOVE : Alignment::Alignments::BOTTOM;
        l.label        = { xAnchor, top ? yAnchor - gap - ink.y : yAnchor + height + gap, width, ink.y };
        l.frame.width  = std::max(width + (2.0f * t), ink.x + (2.0f * textMargin));
        l.frame.height = height + (2.0f * textMargin) + labelMargin + ink.y + t;
        l.frame.x      = xAnchor - ((l.frame.width - width) / 2.0f);
        l.frame.y      = top ? yAnchor - (2.0f * textMargin) - labelMargin - ink.y : yAnchor - t;
    }
    return l;
}

void CheckBox::DoFocusAction(float /*dt*/) {
   if (IsFocused()) {
        SwitchPress();
        Defocus();
   }
}

void CheckBox::SetLabelMargin(float value) {
    if (value >= 0.0f) {
        labelMargin = value;
    } else {
        CPPFX_THROW(std::invalid_argument, "Negative label margin.");
    }
}

float CheckBox::GetLabelMargin() const {
    return labelMargin;
}

float CheckBox::GetTotalWidth() const {
    return CalculateLayout().frame.width + (2.0f * border.GetThickness());
}

float CheckBox::GetTotalHeight() const {
    return CalculateLayout().frame.height + (2.0f * border.GetThickness());
}

std::string CheckBox::GetClassID() {
    return "CheckBox";
}

void CheckBox::SetShape(const CheckBox::Shapes& shape) {
    try {
        ShapeToString(shape);
    } catch (const std::invalid_argument&) {
        CPPFX_THROW(std::invalid_argument, "Invalid shape - cannot set shape.");
    }
    this->shape = shape;
}

CheckBox::Shapes CheckBox::StringToShape(const std::string& shape) const {
    static const std::unordered_map<std::string, CheckBox::Shapes> stringMap = {
        {"X", CheckBox::Shapes::X}, {"CROSS", CheckBox::Shapes::X},
        {"TICK", CheckBox::Shapes::TICK}, {"CHECK", CheckBox::Shapes::TICK},
        {"O", CheckBox::Shapes::O}, {"CIRCLE", CheckBox::Shapes::O}, {"MARU", CheckBox::Shapes::O}, {"GONGPYO", CheckBox::Shapes::O},
        {"RADIO", CheckBox::Shapes::RADIO}
    };

    std::string normal = shape;
    std::transform(normal.begin(), normal.end(), normal.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

    auto it = stringMap.find(normal);
    if (it != stringMap.end()) return it->second;
    CPPFX_THROW(std::invalid_argument, "Invalid shape (" + shape + ")");
}

std::string CheckBox::ShapeToString(const CheckBox::Shapes& shape) const {
    static const std::unordered_map<CheckBox::Shapes, std::string> shapeMap = {
        {CheckBox::Shapes::X,    "X"},
        {CheckBox::Shapes::TICK, "TICK"},
        {CheckBox::Shapes::O,    "O"},
        {CheckBox::Shapes::RADIO,    "RADIO"}
    };

    auto it = shapeMap.find(shape);
    if (it != shapeMap.end()) return it->second;
    CPPFX_THROW(std::invalid_argument, "Invalid shape");
}

void CheckBox::SetShape(const std::string& shape) {
    this->shape = StringToShape(shape);
}

CheckBox::Shapes CheckBox::GetShape() const {
    return shape;
}

std::string CheckBox::GetShapeString() const {
    return ShapeToString(shape);
}

void CheckBox::GetProperties(std::vector<Property*>& out) {
    TextItem::GetProperties(out);
    out.insert(out.end(), {&pressedColour, &clickBorder, &alignment});
}
