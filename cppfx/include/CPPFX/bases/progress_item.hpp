#ifndef CPPFX_PROGRESS_ITEM_H
#define CPPFX_PROGRESS_ITEM_H

#include <string>  // for string

#include "../base_item.hpp"
#include "../properties/font.hpp"
#include "../mixins/has_percentages.hpp"

/**
 *  @file
 *  @brief Contains ProgressItem.
 */

namespace CPPFX {

/**
 *  @class ProgressItem
 *  @brief Base of the progress widgets.
 *  @details Holds the value (0 - 1), the indefinite flag and the percentage display.
 *           Starts indefinite at 0. Setting or changing the value makes it definite.
 */
class ProgressItem : public virtual Item, public HasPercentages {
public:
    Font font{this, "font"}; ///< font of the percentage

    /**
     *  @brief Draws the progress, then the percentage if definite and displaying the value.
     */
    void DrawMyself() const override;
    void DoFocusAction(float dt) override; ///< does nothing

    /**
     *  @brief Sets progress value.
     *  @details Makes the item definite.
     *  @param value 0 - 1
     *  @throws std::out_of_range if value is outside 0 - 1
     */
    void SetProgress(float value);
    /**
     *  @brief Increases the progress value.
     *  @details Clamps to 0 - 1. Makes the item definite.
     *  @param change how much it will increase, can be negative
     */
    void IncreaseProgress(float change);
    /**
     *  @brief Decreases the progress value.
     *  @details Clamps to 0 - 1. Makes the item definite.
     *  @param change how much it will decrease, can be negative
     */
    void DecreaseProgress(float change);
    /**
     *  @brief Gets the progress value.
     *  @returns value between 0 and 1. While indefinite, the last value.
     */
    float GetProgress() const;
    /**
     *  @brief Gets the progress value in percents, rounded down.
     *  @returns whole number between 0 and 100. While indefinite, the last value.
     */
    int GetProgressPercentage() const;

    /** @brief Shows that something is ongoing, without a value. Keeps the last value. */
    void MakeIndefinite();
    /** @brief Shows the value again. */
    void MakeDefinite();
    void SetIndefinite(bool flag); ///< true - indefinite
    bool IsIndefinite() const; ///< true if indefinite

    /** @returns true if definite and at 100% */
    bool IsComplete() const;
    /** @returns true if definite and at 0% */
    bool IsNotStarted() const;

    /** @brief Displays the value in percents while definite. */
    void DoDisplayValue();
    /** @brief Doesn't display the value in percents. */
    void DoNotDisplayValue();
    void SetDisplayValue(bool flag); ///< true - displays the value
    bool IsDisplayingValue() const; ///< true if the value is displayed while definite

    void GetProperties(std::vector<Property*>& out) override; ///< Item's, plus font

protected:
    /**
     *  @brief Constructor for derived progress widgets.
     *  @details Sets font size to a quarter of the height.
     *  @param i fxID of the new item
     */
    explicit ProgressItem(const std::string& i) : Item(i), HasPercentages(true) { font.SetFontSize(height / 4.0f); }

    float value = 0.0f; ///< 0 - 1, kept while indefinite
    bool indefinite = true; ///< whether it's ongoing without a value

    /** @brief Draws the widget itself, without the percentage. */
    virtual void DrawProgress() const = 0;
    /** @brief Draws the percentage. Centred on the item by default. */
    virtual void DrawValue() const;
    /** @brief Draws the border around the item. */
    virtual void DrawBorder() const;

    int GetFilledCount(int total) const; ///< how many of total parts are filled, never counting one before it's reached
};

}

#endif // CPPFX_PROGRESS_ITEM_H
