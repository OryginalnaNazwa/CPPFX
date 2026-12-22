#ifndef CPPFX_HAS_PERCENTAGES_H
#define CPPFX_HAS_PERCENTAGES_H

#include <string>  // for string

/**
 *  @file
 *  @brief Contains HasPercentages.
 */

namespace CPPFX {

/**
 *  @class HasPercentages
 *  @brief Used for widgets that can show percentages.
 *  @details Holds whether they're shown and formats them.
 */
class HasPercentages {
public:
    void DoShowPercentage(); ///< makes the widget show percentages
    void DoNotShowPercentage(); ///< makes the widget not show percentages
    void SetShowingPercentage(bool flag); ///< true - shows them
    bool IsShowingPercentage() const; ///< true if percentages are shown

    /**
     *  @brief Formats a fraction as a percentage, rounded to one decimal place.
     *  @param fraction e.g. 0.425 gives "42.5%", 0.42 gives "42%"
     *  @returns the percentage as text, with the % sign
     */
    static std::string FormatPercentage(float fraction);

protected:
    explicit HasPercentages(bool show) : showPercentage(show) {} ///< show is the default for the widget
    ~HasPercentages() = default;

    bool showPercentage; ///< whether percentages are shown
};

}

#endif // CPPFX_HAS_PERCENTAGES_H
