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
    void DoShowPercentage();
    void DoNotShowPercentage();
    void SetShowingPercentage(bool flag);
    bool IsShowingPercentage() const;

    /**
     *  @brief Formats a fraction as a percentage, rounded to one decimal place.
     *  @param fraction e.g. 0.425 gives "42.5%", 0.42 gives "42%"
     */
    static std::string FormatPercentage(float fraction);

protected:
    explicit HasPercentages(bool show) : showPercentage(show) {}
    ~HasPercentages() = default;

    bool showPercentage;
};

}

#endif // CPPFX_HAS_PERCENTAGES_H
