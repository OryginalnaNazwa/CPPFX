#include "../../include/CPPFX/items/progress_indicator.hpp"
#include "../../include/CPPFX/macros.hpp"
#include "../../include/CPPFX/properties/alignment.hpp"
#include <algorithm>      // for min, max, transform
#include <cctype>         // for toupper
#include <cmath>          // for cos, sin
#include <stdexcept>      // for invalid_argument
#include <unordered_map>  // for unordered_map

using namespace CPPFX;

// --- ProgressIndicator ---

void ProgressIndicator::DoPassiveAction(float dt) {
    const float revolution = (GetDrawnShape() == ARC) ? arc.GetRevolutionDuration() : dots.GetRevolutionDuration();
    timer += dt;
    if (timer >= revolution) timer -= revolution;
}

ProgressIndicator::Shapes ProgressIndicator::GetDrawnShape() const {
    return (IsIndefinite() && !IsIndefiniteCapable(shape)) ? indefiniteShape : shape;
}

float ProgressIndicator::GetSpinAngle(float revolutionDuration) const {
    const float angle = (timer / revolutionDuration) * 360.0f;
    return clockwise ? angle : -angle;
}

void ProgressIndicator::DrawDots() const {
    const Vector2 centre = TranslateXYToCentre();
    const int count = dots.GetCount();
    const float dotSize = dots.GetSize() * GetRadius();
    const float orbit = GetRadius() - dotSize;
    const float step = (clockwise ? 360.0f : -360.0f) / (float)count;
    const float headAngle = startAngle + GetSpinAngle(dots.GetRevolutionDuration());
    const int trail = std::min(dots.GetTrailLength(), count - 1);
    const float minimumAlpha = dots.GetMinimumAlpha();
    const Color base = colour.GetColour();

    for (int k = count - 1; k >= 0; --k) { // faintest first, so the head draws on top
        const float angle = (headAngle - (step * (float)k)) * DEG2RAD;
        const float alpha = (k <= trail)
                          ? 1.0f - ((1.0f - minimumAlpha) * (float)k / (float)(trail + 1))
                          : minimumAlpha;
        Color dot = base;
        dot.a = (unsigned char)((float)base.a * alpha);
        DrawCircleV({centre.x + (std::cos(angle) * orbit), centre.y + (std::sin(angle) * orbit)}, dotSize, dot);
    }
}

void ProgressIndicator::DrawArc() const {
    const Vector2 centre = TranslateXYToCentre();
    const float outer = GetRadius();
    const float inner = outer * (1.0f - arc.GetThickness());
    const float head = startAngle + GetSpinAngle(arc.GetRevolutionDuration());
    const float tail = clockwise ? head - arc.GetLength() : head + arc.GetLength();

    if (trackColour.GetColour().a > 0) DrawRing(centre, inner, outer, 0.0f, 360.0f, 0, trackColour.GetColour());
    DrawRing(centre, inner, outer, std::min(head, tail), std::max(head, tail), 0, colour.GetColour());
}

void ProgressIndicator::DrawCircleFill() const {
    DrawFill(0.0f);
}

void ProgressIndicator::DrawRingFill() const {
    DrawFill(GetRadius() * (1.0f - ring.GetThickness()));
}

void ProgressIndicator::DrawFill(float innerRadius) const {
    const Vector2 centre = TranslateXYToCentre();
    const float outer = GetRadius();
    const float fullTurn = clockwise ? 360.0f : -360.0f;
    const float end = startAngle + (fullTurn * value);

    auto drawSector = [&](float from, float to, const Color& tint) {
        if (from == to || tint.a == 0) return;
        const float low = std::min(from, to), high = std::max(from, to);
        if (innerRadius <= 0.0f) DrawCircleSector(centre, outer, low, high, 0, tint);
        else DrawRing(centre, innerRadius, outer, low, high, 0, tint);
    };

    drawSector(end, startAngle + fullTurn, trackColour.GetColour()); // unfilled part only
    drawSector(startAngle, end, colour.GetColour());
}

void ProgressIndicator::SetShape(Shapes shape) {
    try {
        ShapeToString(shape);
    } catch (const std::invalid_argument&) {
        CPPFX_THROW(std::invalid_argument, "Invalid shape - cannot set shape.");
    }
    this->shape = shape;
}

void ProgressIndicator::SetShape(const std::string& shape) {
    SetShape(StringToShape(shape));
}

ProgressIndicator::Shapes ProgressIndicator::GetShape() const {
    return shape;
}

std::string ProgressIndicator::GetShapeString() const {
    return ShapeToString(shape);
}

void ProgressIndicator::SetIndefiniteShape(Shapes shape) {
    if (!IsIndefiniteCapable(shape)) {
        CPPFX_THROW(std::invalid_argument, "Shape can't be drawn without a value - cannot set indefinite shape.");
    }
    indefiniteShape = shape;
}

void ProgressIndicator::SetIndefiniteShape(const std::string& shape) {
    SetIndefiniteShape(StringToShape(shape));
}

ProgressIndicator::Shapes ProgressIndicator::GetIndefiniteShape() const {
    return indefiniteShape;
}

std::string ProgressIndicator::GetIndefiniteShapeString() const {
    return ShapeToString(indefiniteShape);
}

void ProgressIndicator::MakeClockwise() {
    clockwise = true;
}

void ProgressIndicator::MakeCounterclockwise() {
    clockwise = false;
}

void ProgressIndicator::SetClockwise(bool flag) {
    clockwise = flag;
}

bool ProgressIndicator::IsClockwise() const {
    return clockwise;
}

void ProgressIndicator::SetStartAngle(float degrees) {
    startAngle = degrees;
}

float ProgressIndicator::GetStartAngle() const {
    return startAngle;
}

std::string ProgressIndicator::GetClassID() {
    return "ProgressIndicator";
}

bool ProgressIndicator::IsIndefiniteCapable(Shapes shape) {
    switch (shape) {
        case DOTS:
        case ARC:
            return true;
        case CIRCLE:
        case RING:
            return false;
    }
    return false;
}

ProgressIndicator::Shapes ProgressIndicator::StringToShape(const std::string& shape) const {
    static const std::unordered_map<std::string, Shapes> shapeMap = {
        {"DOTS", DOTS},
        {"ARC", ARC},
        {"CIRCLE", CIRCLE},
        {"RING", RING}
    };

    std::string normal = shape;
    std::transform(normal.begin(), normal.end(), normal.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

    auto it = shapeMap.find(normal);
    if (it != shapeMap.end()) return it->second;

    CPPFX_THROW(std::invalid_argument, "Invalid shape (" + shape + ")");
}

std::string ProgressIndicator::ShapeToString(Shapes shape) const {
    switch (shape) {
        case DOTS:   return "DOTS";
        case ARC:    return "ARC";
        case CIRCLE: return "CIRCLE";
        case RING:   return "RING";
    }
    CPPFX_THROW(std::invalid_argument, "Invalid shape");
}

void ProgressIndicator::DrawProgress() const {
    switch (GetDrawnShape()) {
        case DOTS:   DrawDots();       break;
        case ARC:    DrawArc();        break;
        case CIRCLE: DrawCircleFill(); break;
        case RING:   DrawRingFill();   break;
    }
}

void ProgressIndicator::DrawValue() const {
    const Vector2 corner = TranslateXYToCorner();
    font.DrawAligned(FormatPercentage((float)GetFilledCount(1000) / 1000.0f), Alignment::CENTRE, corner.x, corner.y, width, width);
}

void ProgressIndicator::DrawBorder() const {
    border.DrawMyself(TranslateXToCorner(), TranslateYToCorner(), width, width);
}

// --- ProgressIndicator::Dots ---

void ProgressIndicator::Dots::SetCount(int count) {
    if (count < 1) {
        CPPFX_THROW_NO_ITEM(std::invalid_argument, owner->GetFxID(), owner->GetID(), "Dot count less than 1 - cannot set it.");
    }
    this->count = count;
}

int ProgressIndicator::Dots::GetCount() const {
    return count;
}

void ProgressIndicator::Dots::SetSize(float fraction) {
    if (!(fraction > 0.0f && fraction < 1.0f)) {
        CPPFX_THROW_NO_ITEM(std::invalid_argument, owner->GetFxID(), owner->GetID(), "Dot size outside (0, 1) - cannot set it.");
    }
    size = fraction;
}

float ProgressIndicator::Dots::GetSize() const {
    return size;
}

void ProgressIndicator::Dots::SetTrailLength(int length) {
    if (length < 0) {
        CPPFX_THROW_NO_ITEM(std::invalid_argument, owner->GetFxID(), owner->GetID(), "Negative trail length - cannot set it.");
    }
    trailLength = length;
}

int ProgressIndicator::Dots::GetTrailLength() const {
    return trailLength;
}

void ProgressIndicator::Dots::SetMinimumAlpha(float alpha) {
    if (!(alpha >= 0.0f && alpha <= 1.0f)) {
        CPPFX_THROW_NO_ITEM(std::invalid_argument, owner->GetFxID(), owner->GetID(), "Minimum alpha outside 0 - 1 - cannot set it.");
    }
    minimumAlpha = alpha;
}

float ProgressIndicator::Dots::GetMinimumAlpha() const {
    return minimumAlpha;
}

void ProgressIndicator::Dots::SetRevolutionDuration(float seconds) {
    if (!(seconds > 0.0f)) {
        CPPFX_THROW_NO_ITEM(std::invalid_argument, owner->GetFxID(), owner->GetID(), "Revolution duration must be positive - cannot set it.");
    }
    revolutionDuration = seconds;
}

float ProgressIndicator::Dots::GetRevolutionDuration() const {
    return revolutionDuration;
}

// --- ProgressIndicator::Arc ---

void ProgressIndicator::Arc::SetLength(float degrees) {
    if (!(degrees > 0.0f && degrees < 360.0f)) {
        CPPFX_THROW_NO_ITEM(std::invalid_argument, owner->GetFxID(), owner->GetID(), "Arc length outside (0, 360) - cannot set it.");
    }
    length = degrees;
}

float ProgressIndicator::Arc::GetLength() const {
    return length;
}

void ProgressIndicator::Arc::SetThickness(float fraction) {
    if (!(fraction > 0.0f && fraction <= 1.0f)) {
        CPPFX_THROW_NO_ITEM(std::invalid_argument, owner->GetFxID(), owner->GetID(), "Arc thickness outside (0, 1] - cannot set it.");
    }
    thickness = fraction;
}

float ProgressIndicator::Arc::GetThickness() const {
    return thickness;
}

void ProgressIndicator::Arc::SetRevolutionDuration(float seconds) {
    if (!(seconds > 0.0f)) {
        CPPFX_THROW_NO_ITEM(std::invalid_argument, owner->GetFxID(), owner->GetID(), "Revolution duration must be positive - cannot set it.");
    }
    revolutionDuration = seconds;
}

float ProgressIndicator::Arc::GetRevolutionDuration() const {
    return revolutionDuration;
}

// --- ProgressIndicator::Ring ---

void ProgressIndicator::Ring::SetThickness(float fraction) {
    if (!(fraction > 0.0f && fraction <= 1.0f)) {
        CPPFX_THROW_NO_ITEM(std::invalid_argument, owner->GetFxID(), owner->GetID(), "Ring thickness outside (0, 1] - cannot set it.");
    }
    thickness = fraction;
}

float ProgressIndicator::Ring::GetThickness() const {
    return thickness;
}
