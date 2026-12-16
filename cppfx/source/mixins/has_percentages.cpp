#include "../../include/CPPFX/mixins/has_percentages.hpp"
#include <cmath>     // for lround
#include <raylib.h>

using namespace CPPFX;

void HasPercentages::DoShowPercentage() {
    showPercentage = true;
}

void HasPercentages::DoNotShowPercentage() {
    showPercentage = false;
}

void HasPercentages::SetShowingPercentage(bool flag) {
    showPercentage = flag;
}

bool HasPercentages::IsShowingPercentage() const {
    return showPercentage;
}

std::string HasPercentages::FormatPercentage(float fraction) {
    const int tenths = (int)std::lround(fraction * 1000.0f);
    if (tenths % 10 == 0) return TextFormat("%d%%", tenths / 10);
    return TextFormat("%.1f%%", (float)tenths / 10.0f);
}
