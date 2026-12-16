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

    PieChart() : Item("PieChart"), Circular(), Chart("PieChart"), HasPercentages(false), showLabels(false) {}

    void DoFocusAction(float dt) override;
    void DrawMyself() const override;

    void DoShowLabels();
    void DoNotShowLabels();
    void SetShowingLabels(const bool& flag);
    bool IsShowingLabels() const;

    void DoShowPercentage();
    void DoNotShowPercentage();
    void SetShowingPercentage(const bool& flag);
    bool IsShowingPercentage() const;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

private:
    bool showLabels;
};

}

#endif // CPPFX_PIE_CHART_H
