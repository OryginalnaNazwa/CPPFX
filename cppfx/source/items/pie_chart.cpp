#include "../../include/CPPFX/items/pie_chart.hpp"
#include "../../include/CPPFX/properties/alignment.hpp"
#include <algorithm>  // for max
#include <cmath>      // for cos, sin
#include <cstddef>    // for size_t
#include <numeric>    // for accumulate
#include <vector>     // for vector
#include <raylib.h>

using namespace CPPFX;

void PieChart::DrawMyself() const {
    if (values.empty()) {
        return;
    }
    double sum = std::accumulate(values.begin(), values.end(), 0.0);
    std::vector<Color> colours = {BLUE, RED, GREEN, PINK, BROWN, DARKGREEN, PURPLE}; //TODO Add user colours

    border.DrawMyself(TranslateXToCorner(), TranslateYToCorner(), width, width);

    float currentAngle = 0.0f;
    size_t index = 0;
    for (auto& element : values) {
        double percent = element / sum;
        Color c;
        if (index >= colours.size()) {
            c = colours[index % colours.size()];
        } else c = colours[index];

        DrawCircleSector(Vector2{TranslateXToCentre(), TranslateYToCentre()}, GetRadius(), currentAngle, currentAngle + (percent * 360), std::max(4, (int)(percent * 36)), c);

        if (showPercentage) {
            const float textAngle = currentAngle + (180.0f * percent);
            const std::string valueString = FormatPercentage((float)percent);

            const float px = TranslateXToCentre() + (GetRadius() / 2.0f * (float)cos(textAngle * DEG2RAD));
            const float py = TranslateYToCentre() + (GetRadius() / 2.0f * (float)sin(textAngle * DEG2RAD));
            font.DrawAligned(valueString, Alignment::CENTRE, px, py, 0.0f, 0.0f);
        }

        if (showLabels) {
            const float textAngle = currentAngle + (180.0f * percent);
            const std::string shown = (values.size() == labels.size())
                ? labels[index]
                : ((element == (int)element) ? TextFormat("%d", (int)element)
                                             : TextFormat("%.2f", element));

            Alignment::Alignments a = Alignment::CENTRE;
            if (textAngle > 90.0f && textAngle < 270.0f)      a = Alignment::CENTRE_RIGHT;
            else if (textAngle < 90.0f || textAngle > 270.0f) a = Alignment::CENTRE_LEFT;

            const float pad = (a == Alignment::CENTRE_LEFT) ? border.GetThickness()
                            : (a == Alignment::CENTRE_RIGHT) ? -border.GetThickness()
                            : 0.0f;
            const float lx = TranslateXToCentre() + (GetRadius() * (float)cos(textAngle * DEG2RAD)) + pad;
            const float ly = TranslateYToCentre() + (GetRadius() * (float)sin(textAngle * DEG2RAD));
            font.DrawAligned(shown, a, lx, ly, 0.0f, 0.0f);
        }
        currentAngle += 360.0f * percent;
        index++;
    }
}

void PieChart::DoFocusAction(float /*dt*/) {
    return;
}

void PieChart::DoShowLabels() {
    showLabels = true;
}

void PieChart::DoNotShowLabels() {
    showLabels = false;
}

void PieChart::SetShowingLabels(const bool& flag) {
    showLabels = flag;
}

bool PieChart::IsShowingLabels() const {
    return showLabels;
}

void PieChart::DoShowPercentage() {
    showPercentage =  true;
}

void PieChart::DoNotShowPercentage() {
    showPercentage = false;
}

void PieChart::SetShowingPercentage(const bool& flag) {
    showPercentage = flag;
}

bool PieChart::IsShowingPercentage() const {
    return showPercentage;
}

std::string PieChart::GetClassID() {
    return "PieChart";
}
