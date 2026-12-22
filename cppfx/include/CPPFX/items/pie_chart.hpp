#ifndef CPPFX_PIE_CHART_H
#define CPPFX_PIE_CHART_H

#include <string>  // for string

#include "../base_item.hpp"
#include "../mixins/circular.hpp"
#include "../mixins/has_percentages.hpp"
#include "../bases/chart.hpp"

/**
 *  @file
 *  @brief Contains PieChart.
 */

namespace CPPFX {

/**
 *  @class PieChart
 *  @brief Pie chart of the Chart's values.
 *  @details Can show labels and percentages. Labels are shown only if every value has one, otherwise the values are shown instead.
 */
class PieChart : public Chart, virtual public Circular, public HasPercentages {
public:

    PieChart() : Item("PieChart"), Chart("PieChart"), HasPercentages(false) {}

    void DoFocusAction(float dt) override; ///< does nothing
    void DrawMyself() const override;

    void DoShowLabels(); ///< shows the labels around the chart
    void DoNotShowLabels(); ///< hides the labels. Default
    void SetShowingLabels(const bool& flag); ///< true - shows the labels
    bool IsShowingLabels() const; ///< true if labels are shown

    void DoShowPercentage(); ///< shows percentages on the slices
    void DoNotShowPercentage(); ///< hides the percentages. Default
    void SetShowingPercentage(const bool& flag); ///< true - shows the percentages
    bool IsShowingPercentage() const; ///< true if percentages are shown

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

private:
    bool showLabels = false; ///< whether labels are shown
};

}

#endif // CPPFX_PIE_CHART_H
