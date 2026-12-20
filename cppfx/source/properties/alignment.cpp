#include "../../include/CPPFX/properties/alignment.hpp"
#include "../../include/CPPFX/macros.hpp"
#include <algorithm>      // for transform
#include <cctype>         // for toupper
#include <stdexcept>      // for invalid_argument
#include <unordered_map>  // for unordered_map

using namespace CPPFX;

//--- Alignment ---

//--- Setters ---
void Alignment::SetAlignment(const Alignments& alignment) {
    this->alignment = alignment;
}

void Alignment::SetAlignment(const std::string& alignment) {
    try {
        this->alignment = StringToAlignment(alignment);
    } catch (const std::invalid_argument& e) {
        CPPFX_THROW_PROPERTY(std::invalid_argument, e.what());
    }
}

Alignment::Alignments Alignment::GetAlignment() const {
    return this->alignment;
}

bool Alignment::operator==(const Alignment& other) const {
    return alignment == other.alignment;
}

std::string Alignment::GetAlignmentString() const {
    try {
        return AlignmentToString(this->alignment);
    } catch (const std::invalid_argument& e) {
        CPPFX_THROW_PROPERTY(std::invalid_argument, e.what());
    }
}

Alignment::Alignments Alignment::StringToAlignment(const std::string& alignment_string) {
    static const std::unordered_map<std::string, Alignments> map = {
        {"TOP_CENTRE", TOP_CENTRE}, {"TOP_CENTER", TOP_CENTRE}, {"TOP", TOP_CENTRE}, {"ABOVE", TOP_CENTRE}, {"UP", TOP_CENTRE},
        {"TOP_LEFT",   TOP_LEFT},
        {"TOP_RIGHT",  TOP_RIGHT},
        {"CENTRE_LEFT",  CENTRE_LEFT},  {"CENTER_LEFT", CENTRE_LEFT}, {"LEFT", CENTRE_LEFT},
        {"CENTRE",       CENTRE},       {"CENTER", CENTRE}, {"MIDDLE", CENTRE},
        {"CENTRE_RIGHT", CENTRE_RIGHT}, {"CENTER_RIGHT", CENTRE_RIGHT}, {"RIGHT", CENTRE_RIGHT},
        {"BOTTOM_LEFT",   BOTTOM_LEFT},
        {"BOTTOM_CENTRE", BOTTOM_CENTRE}, {"BOTTOM_CENTER", BOTTOM_CENTRE}, {"BOTTOM", BOTTOM_CENTRE}, {"DOWN", BOTTOM_CENTRE}, {"UNDER", BOTTOM_CENTRE},
        {"BOTTOM_RIGHT",  BOTTOM_RIGHT},
    };

    std::string normal = alignment_string;
    std::transform(normal.begin(), normal.end(), normal.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

    auto it = map.find(normal);
    if (it != map.end()) return it->second;
    CPPFX_THROW_NO_ITEM(std::invalid_argument, "Alignment", "StringToAlignment", "No alignment of such name found: " + alignment_string);
}

std::string Alignment::AlignmentToString(const Alignments& alignment) {
    switch (alignment) {
        case Alignments::TOP_LEFT:      return "TOP_LEFT";
        case Alignments::TOP_CENTRE:    return "TOP_CENTRE";
        case Alignments::TOP_RIGHT:     return "TOP_RIGHT";
        case Alignments::CENTRE_LEFT:   return "CENTRE_LEFT";
        case Alignments::CENTRE:        return "CENTRE";
        case Alignments::CENTRE_RIGHT:  return "CENTRE_RIGHT";
        case Alignments::BOTTOM_LEFT:   return "BOTTOM_LEFT";
        case Alignments::BOTTOM_CENTRE: return "BOTTOM_CENTRE";
        case Alignments::BOTTOM_RIGHT:  return "BOTTOM_RIGHT";
    }
    CPPFX_THROW_NO_ITEM(std::invalid_argument, "Alignment", "AlignmentToString", "No alignment found");
}

bool Alignment::IsRightAlignment() const {
    return alignment == Alignment::Alignments::TOP_RIGHT || alignment == Alignment::Alignments::CENTRE_RIGHT || alignment == Alignment::Alignments::BOTTOM_RIGHT;
}

bool Alignment::IsLeftAlignment() const {
    return alignment == Alignment::Alignments::TOP_LEFT || alignment == Alignment::Alignments::CENTRE_LEFT || alignment == Alignment::Alignments::BOTTOM_LEFT;
}

bool Alignment::IsCentreColumnAlignment() const {
    return alignment == Alignment::Alignments::TOP_CENTRE || alignment == Alignment::Alignments::CENTRE || alignment == Alignment::Alignments::BOTTOM_CENTRE;
}

bool Alignment::IsCentreRowAlignment() const {
    return alignment == Alignment::Alignments::CENTRE_LEFT || alignment == Alignment::Alignments::CENTRE || alignment == Alignment::Alignments::CENTRE_RIGHT;
}

bool Alignment::IsBottomAlignment() const {
    return alignment == Alignment::Alignments::BOTTOM_CENTRE || alignment == Alignment::Alignments::BOTTOM_LEFT || alignment == Alignment::Alignments::BOTTOM_RIGHT;
}

bool Alignment::IsTopAlignment() const {
    return alignment == Alignment::Alignments::TOP_CENTRE || alignment == Alignment::Alignments::TOP_LEFT || alignment == Alignment::Alignments::TOP_RIGHT;
}

float Alignment::GetAlignedX(float boxX, float contentWidth, float boxWidth) const {
    if (contentWidth < 0.0f) {
        CPPFX_THROW_PROPERTY(std::invalid_argument, "Cannot align x: negative content's width");
    }
    if (boxWidth < 0.0f) {
        CPPFX_THROW_PROPERTY(std::invalid_argument, "Cannot align x: negative box's width");
    }
    switch (alignment) {
        case TOP_LEFT:
        case CENTRE_LEFT:
        case BOTTOM_LEFT: return boxX; // left is the default
        case TOP_CENTRE:
        case CENTRE:
        case BOTTOM_CENTRE: return boxX + (boxWidth / 2.0f) - (contentWidth / 2.0f); // move to the half of the box, move back by half of the alignee
        case TOP_RIGHT:
        case CENTRE_RIGHT:
        case BOTTOM_RIGHT: return (boxX + boxWidth) - contentWidth; // move to the far right, go back by alignee's width
    }
    return boxX; // shouldn't happen
}

float Alignment::GetAlignedY(float boxY, float contentHeight, float boxHeight) const {
    if (boxHeight < 0.0f) {
        CPPFX_THROW_PROPERTY(std::invalid_argument, "Cannot align y: negative box's height");
    }
    if (contentHeight < 0.0f) {
        CPPFX_THROW_PROPERTY(std::invalid_argument, "Cannot align y: negative content's height");
    }

    switch (alignment) {
        case TOP_LEFT:
        case TOP_CENTRE:
        case TOP_RIGHT:  return boxY; // top is the default
        case CENTRE_LEFT:
        case CENTRE:
        case CENTRE_RIGHT: return boxY + (boxHeight / 2.0f) - (contentHeight / 2.0f); // move to the half of the box, move back by half of the alignee
        case BOTTOM_CENTRE:
        case BOTTOM_LEFT:
        case BOTTOM_RIGHT: return (boxY + boxHeight) - contentHeight; // move to the far down, go back by alignee's height
    }
    return boxY; // shouldn't happen
}

Vector2 Alignment::GetAlignedXY(float boxX, float boxY, float boxWidth, float boxHeight,
                                float contentWidth, float contentHeight) const {
    return Vector2{ GetAlignedX(boxX, contentWidth,  boxWidth),
                    GetAlignedY(boxY, contentHeight, boxHeight) };
}
