#include "../../include/CPPFX/items/progress_bar.hpp"
#include "../../include/CPPFX/macros.hpp"
#include <algorithm>      // for transform, min, max, clamp
#include <cctype>         // for toupper
#include <cmath>          // for lround
#include <limits>         // for numeric_limits
#include <stdexcept>      // for invalid_argument
#include <unordered_map>  // for unordered_map

using namespace CPPFX;

// --- ProgressBar::Sweep ---

void ProgressBar::Sweep::SetLength(float fraction) {
    if (!(fraction > 0.0f && fraction <= 1.0f)) {
        CPPFX_THROW_NO_ITEM(std::invalid_argument, owner->GetFxID(), owner->GetID(), "Sweep length outside (0, 1] - cannot set it.");
    }
    length = fraction;
}

float ProgressBar::Sweep::GetLength() const {
    return length;
}

void ProgressBar::Sweep::SetPassDuration(float seconds) {
    if (!(seconds > 0.0f)) {
        CPPFX_THROW_NO_ITEM(std::invalid_argument, owner->GetFxID(), owner->GetID(), "Pass duration must be positive - cannot set it.");
    }
    passDuration = seconds;
}

float ProgressBar::Sweep::GetPassDuration() const {
    return passDuration;
}

void ProgressBar::Sweep::SetMotion(Motions motion) {
    try {
        MotionToString(motion);
    } catch (const std::invalid_argument&) {
        CPPFX_THROW_NO_ITEM(std::invalid_argument, owner->GetFxID(), owner->GetID(), "Invalid motion - cannot set motion.");
    }
    this->motion = motion;
}

void ProgressBar::Sweep::SetMotion(const std::string& motion) {
    SetMotion(StringToMotion(motion));
}

ProgressBar::Sweep::Motions ProgressBar::Sweep::GetMotion() const {
    return motion;
}

std::string ProgressBar::Sweep::GetMotionString() const {
    return MotionToString(motion);
}

ProgressBar::Sweep::Motions ProgressBar::Sweep::StringToMotion(const std::string& motion) const {
    static const std::unordered_map<std::string, Motions> motionMap = {
        {"WRAP", WRAP},
        {"BOUNCE", BOUNCE}
    };

    std::string normal = motion;
    std::transform(normal.begin(), normal.end(), normal.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

    auto it = motionMap.find(normal);
    if (it != motionMap.end()) return it->second;

    CPPFX_THROW_NO_ITEM(std::invalid_argument, owner->GetFxID(), owner->GetID(), "Invalid motion (" + motion + ")");
}

std::string ProgressBar::Sweep::MotionToString(Motions motion) const {
    switch (motion) {
        case WRAP:   return "WRAP";
        case BOUNCE: return "BOUNCE";
    }
    CPPFX_THROW_NO_ITEM(std::invalid_argument, owner->GetFxID(), owner->GetID(), "Invalid motion");
}

// --- ProgressBar ---

void ProgressBar::SetShape(Shapes shape) {
    try {
        ShapeToString(shape);
    } catch (const std::invalid_argument&) {
        CPPFX_THROW(std::invalid_argument, "Invalid shape - cannot set shape.");
    }
    this->shape = shape;
}

void ProgressBar::SetShape(const std::string& shape) {
    SetShape(StringToShape(shape));
}

ProgressBar::Shapes ProgressBar::GetShape() const {
    return shape;
}

std::string ProgressBar::GetShapeString() const {
    return ShapeToString(shape);
}

ProgressBar::Shapes ProgressBar::StringToShape(const std::string& shape) const {
    static const std::unordered_map<std::string, Shapes> shapeMap = {
        {"FILL", FILL},
        {"SWEEP", SWEEP}
    };

    std::string normal = shape;
    std::transform(normal.begin(), normal.end(), normal.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

    auto it = shapeMap.find(normal);
    if (it != shapeMap.end()) return it->second;

    CPPFX_THROW(std::invalid_argument, "Invalid shape (" + shape + ")");
}

std::string ProgressBar::ShapeToString(Shapes shape) const {
    switch (shape) {
        case FILL:  return "FILL";
        case SWEEP: return "SWEEP";
    }
    CPPFX_THROW(std::invalid_argument, "Invalid shape");
}

void ProgressBar::SetBarMargin(float value) {
    if (value < 0.0f) {
        CPPFX_THROW(std::invalid_argument, "Negative bar margin.");
    }
    barMargin = value;
    if (barMargin > GetMaxBarMargin()) {
        CPPFX_WARN("In " + fxID + " " + ID + ": bar margin " + std::to_string(value) + " doesn't fit - drawn as " + std::to_string(GetMaxBarMargin()) + ".");
    }
}

float ProgressBar::GetBarMargin() const {
    return barMargin;
}

void ProgressBar::SetNumberOfSegments(int value) {
    if (value < 1) {
        CPPFX_THROW(std::invalid_argument, "Number of segments less than 1.");
    }
    numberOfSegments = value;
    if (gapBetweenSegments > GetMaxGap()) {
        CPPFX_WARN("In " + fxID + " " + ID + ": gap between segments doesn't fit " + std::to_string(value) + " segments - drawn as " + std::to_string(GetMaxGap()) + ".");
    }
}

int ProgressBar::GetNumberOfSegments() const {
    return numberOfSegments;
}

void ProgressBar::SetGapBetweenSegments(float value) {
    if (value < 0.0f) {
        CPPFX_THROW(std::invalid_argument, "Negative width of gap between segments.");
    }
    gapBetweenSegments = value;
    if (gapBetweenSegments > GetMaxGap()) {
        CPPFX_WARN("In " + fxID + " " + ID + ": gap between segments " + std::to_string(value) + " doesn't fit - drawn as " + std::to_string(GetMaxGap()) + ".");
    }
}

float ProgressBar::GetGapBetweenSegments() const {
    return gapBetweenSegments;
}

void ProgressBar::SetSegments(int number, float gap) {
    if (number < 1) {
        CPPFX_THROW(std::invalid_argument, "Number of segments less than 1.");
    }
    if (gap < 0.0f) {
        CPPFX_THROW(std::invalid_argument, "Negative width of gap between segments.");
    }
    numberOfSegments = number;
    gapBetweenSegments = gap;
    if (gapBetweenSegments > GetMaxGap()) {
        CPPFX_WARN("In " + fxID + " " + ID + ": gap between segments " + std::to_string(gap) + " doesn't fit " + std::to_string(number) + " segments - drawn as " + std::to_string(GetMaxGap()) + ".");
    }
}

void ProgressBar::Segmented() {
    segmented = true;
}

void ProgressBar::Solid() {
    segmented = false;
}

void ProgressBar::SetSegmented(bool flag) {
    segmented = flag;
}

bool ProgressBar::IsSegmented() const {
    return segmented;
}

std::string ProgressBar::GetClassID() {
    return "ProgressBar";
}

float ProgressBar::GetMaxBarMargin() const {
    return std::min(width, height) / 2.0f;
}

float ProgressBar::GetEffectiveBarMargin() const {
    return std::min(barMargin, GetMaxBarMargin());
}

float ProgressBar::GetMaxGap() const {
    if (numberOfSegments < 2) return std::numeric_limits<float>::max(); // no gaps to fit
    const float innerWidth = width - (2.0f * GetEffectiveBarMargin());
    return std::max(0.0f, (innerWidth - ((float)numberOfSegments * minimumSegmentWidth)) / (float)(numberOfSegments - 1));
}

float ProgressBar::GetEffectiveGap() const {
    return std::min(gapBetweenSegments, GetMaxGap());
}

::Rectangle ProgressBar::GetInnerRectangle() const {
    const float margin = GetEffectiveBarMargin();
    return ::Rectangle{xAnchor + margin, yAnchor + margin, width - (2.0f * margin), height - (2.0f * margin)};
}

float ProgressBar::GetSegmentWidth() const {
    return (GetInnerRectangle().width - (GetEffectiveGap() * (float)(numberOfSegments - 1))) / (float)numberOfSegments;
}

int ProgressBar::GetSweepSegments() const {
    return std::clamp((int)std::lround(sweep.GetLength() * (float)numberOfSegments), 1, numberOfSegments);
}

void ProgressBar::DoPassiveAction(float dt) {
    const float passes = (sweep.GetMotion() == Sweep::BOUNCE) ? 2.0f : 1.0f; // there and back
    const float cycle = passes * sweep.GetPassDuration();
    timer += dt;
    if (timer >= cycle) timer -= cycle;
}

float ProgressBar::GetSweepPhase() const {
    const float phase = timer / sweep.GetPassDuration();
    if (sweep.GetMotion() == Sweep::BOUNCE && phase > 1.0f) return 2.0f - phase; // on the way back
    return phase;
}

void ProgressBar::DrawProgress() const {
    DrawRectangleRec(::Rectangle{xAnchor, yAnchor, width, height}, colour.GetColour());
    if (IsIndefinite() || shape == SWEEP) {
        if (segmented) DrawSegmentedSweep();
        else DrawSweep();
    } else {
        if (segmented) DrawSegments();
        else DrawSolid();
    }
}

void ProgressBar::DrawSolid() const {
    const ::Rectangle inner = GetInnerRectangle();
    DrawRectangleRec(::Rectangle{inner.x, inner.y, value * inner.width, inner.height}, barColour.GetColour());
}

void ProgressBar::DrawSegment(int index) const {
    const ::Rectangle inner = GetInnerRectangle();
    const float segmentWidth = GetSegmentWidth();
    DrawRectangleRec(::Rectangle{inner.x + ((float)index * (segmentWidth + GetEffectiveGap())), inner.y, segmentWidth, inner.height}, barColour.GetColour());
}

void ProgressBar::DrawSegments() const {
    const int filled = GetFilledCount(numberOfSegments);
    for (int i = 0; i < filled; ++i) DrawSegment(i);
}

void ProgressBar::DrawSweep() const {
    const ::Rectangle inner = GetInnerRectangle();
    const float chunk = sweep.GetLength();
    const float phase = GetSweepPhase();
    const float start = (sweep.GetMotion() == Sweep::WRAP)
                      ? (phase * (1.0f + chunk)) - chunk // slides in from the left edge and out past the right
                      : phase * (1.0f - chunk);          // stays inside the bar
    const float left = std::max(start, 0.0f), right = std::min(start + chunk, 1.0f);
    if (right <= left) return;
    DrawRectangleRec(::Rectangle{inner.x + (left * inner.width), inner.y, (right - left) * inner.width, inner.height}, barColour.GetColour());
}

void ProgressBar::DrawSegmentedSweep() const {
    const int lit = GetSweepSegments();
    const float phase = GetSweepPhase();
    int first;
    if (sweep.GetMotion() == Sweep::WRAP) {
        const int positions = numberOfSegments + lit - 1; // enters and leaves one segment at a time
        first = std::min((int)(phase * (float)positions), positions - 1) - (lit - 1);
    } else {
        const int positions = numberOfSegments - lit + 1; // stays inside the bar
        first = std::min((int)(phase * (float)positions), positions - 1);
    }
    for (int i = std::max(first, 0); i < std::min(first + lit, numberOfSegments); ++i) DrawSegment(i);
}
