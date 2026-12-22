#include "../../include/CPPFX/bases/progress_item.hpp"
#include "../../include/CPPFX/macros.hpp"
#include "../../include/CPPFX/properties/alignment.hpp"
#include <algorithm>  // for clamp
#include <cmath>      // for floor
#include <stdexcept>  // for out_of_range

using namespace CPPFX;

void ProgressItem::DrawMyself() const {
    DrawProgress();
    DrawBorder();
    if (!indefinite && showPercentage) DrawValue();
}

void ProgressItem::DoFocusAction(float /*dt*/) {
    return;
}

void ProgressItem::SetProgress(float value) {
    if (!(value >= 0.0f && value <= 1.0f)) {
        CPPFX_THROW(std::out_of_range, "Progress (" + std::to_string(value) + ") beyond valid range (0.0f - 1.0f) - cannot set progress.");
    }
    this->value = value;
    MakeDefinite();
}

void ProgressItem::IncreaseProgress(float change) {
    value = std::clamp(value + change, 0.0f, 1.0f);
    MakeDefinite();
}

void ProgressItem::DecreaseProgress(float change) {
    IncreaseProgress(-change);
}

float ProgressItem::GetProgress() const {
    return value;
}

int ProgressItem::GetProgressPercentage() const {
    return GetFilledCount(100);
}

void ProgressItem::MakeIndefinite() {
    indefinite = true;
}

void ProgressItem::MakeDefinite() {
    indefinite = false;
}

void ProgressItem::SetIndefinite(bool flag) {
    indefinite = flag;
}

bool ProgressItem::IsIndefinite() const {
    return indefinite;
}

bool ProgressItem::IsComplete() const {
    if (indefinite) return false;
    return value >= 1.0f;
}

bool ProgressItem::IsNotStarted() const {
    if (indefinite) return false;
    return value <= 0.0f;
}

void ProgressItem::DoDisplayValue() {
    DoShowPercentage();
}

void ProgressItem::DoNotDisplayValue() {
    DoNotShowPercentage();
}

void ProgressItem::SetDisplayValue(bool flag) {
    SetShowingPercentage(flag);
}

bool ProgressItem::IsDisplayingValue() const {
    return IsShowingPercentage();
}

void ProgressItem::GetProperties(std::vector<Property*>& out) {
    Item::GetProperties(out);
    out.insert(out.end(), {&font});
}

void ProgressItem::DrawValue() const {
    font.DrawAligned(FormatPercentage((float)GetFilledCount(1000) / 1000.0f), Alignment::CENTRE, xAnchor, yAnchor, width, height);
}

void ProgressItem::DrawBorder() const {
    border.DrawMyself(xAnchor, yAnchor, width, height);
}

int ProgressItem::GetFilledCount(int total) const {
    constexpr float epsilon = 1e-3f; // absorbs float error, e.g. 0.29f * 100 = 28.9999
    return std::clamp((int)std::floor((value * (float)total) + epsilon), 0, total);
}
