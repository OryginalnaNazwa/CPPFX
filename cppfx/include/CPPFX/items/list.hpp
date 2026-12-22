#ifndef CPPFX_LIST_H
#define CPPFX_LIST_H

#include <algorithm>    // for sort, reverse
#include <cstddef>      // for size_t
#include <functional>   // for function
#include <stdexcept>    // for out_of_range, runtime_error
#include <string>       // for string, to_string
#include <type_traits>  // for is_same_v
#include <vector>       // for vector

#include "../macros.hpp"
#include "../base_item.hpp"
#include "../properties/font.hpp"
#include "../mixins/padded.hpp"

/**
 *  @file
 *  @brief Contains List.
 */

namespace CPPFX {

/**
 *  @class List
 *  @brief Shows values as text, in a column or a row.
 *  @details Strings are shown as they are, numbers through std::to_string. Anything else needs SetDisplayMethod.
 */
template<typename T>
class List : public virtual Item, public virtual Padded {
public:
    /// Item's, plus font
    void GetProperties(std::vector<Property*>& out) override {
        Item::GetProperties(out);
        out.insert(out.end(), {&font});
    }

    Font font{this, "font"}; ///< font of the items


    List() : Item("List") { font.SetFontSize(height / 4); }

    /** @brief Adds an item at the end. */
    void AddItem(const T& item) {
        items.push_back(item);
    }
    /** @brief Removes the item at index. @throws std::out_of_range if index is invalid */
    void RemoveItem(int index) {
        if (index < 0 || (size_t)(index) >= items.size()) {
            CPPFX_THROW(std::out_of_range,"Index beyond range at removal.");
        }
        items.erase(items.begin() + index);
    }
    /** @brief Replaces the item at index. @throws std::out_of_range if index is invalid */
    void ReplaceItem(int index, const T& item) {
        if (index < 0 || (size_t)(index) >= items.size()) {
            CPPFX_THROW(std::out_of_range,"Index beyond range at replacing.");
        }
        items[index] = item;
    }

    /** @brief Gets the item at index. @throws std::out_of_range if index is invalid */
    const T& GetItem(int index) const {
        if (index < 0 || (size_t)(index) >= items.size()) {
            CPPFX_THROW(std::out_of_range,"Index beyond range at getting.");
        }
        return items[index];
    }
    /** @brief Gets a copy of all items. */
    std::vector<T> GetItems() const {
        return items;
    }

    /** @brief Sorts the items with operator<, ascending. Once - items added later go at the end. */
    void Sort() {
        std::sort(items.begin(), items.end());
    }
    /** @brief Sorts the items with operator<, descending. */
    void ReverseSort() {
        std::sort(items.begin(), items.end());
        std::reverse(items.begin(), items.end());
    }
    /**
     *  @brief Sorts the items with a given comparator.
     *  @param sortingMethod as in std::sort, true if the first argument goes before the second
     */
    template<typename Compare>
    void SortBy(Compare sortingMethod) {
        std::sort(items.begin(), items.end(), sortingMethod);
    }

    /**
     *  @brief Sorts the items with a given comparator, then reverses them.
     *  @param sortingMethod as in std::sort, true if the first argument goes before the second
     */
    template<typename Compare>
    void ReverseSortBy(Compare sortingMethod) {
        std::sort(items.begin(), items.end(), sortingMethod);
        std::reverse(items.begin(), items.end());
    }

    /** @brief Sets how an item is turned into text. */
    void SetDisplayMethod(const std::function<std::string(const T&)>& displayMethod) {
        this->displayMethod = displayMethod;
    }

    /** @brief Number of items. */
    size_t GetSize() const {
        return items.size();
    }


    /**
     *  @brief Draws the items one after another.
     *  @throws std::runtime_error if display method not set for a type that is not a string nor is able to use to_string.
     *  @see Item::DrawMyself
     */
    void DrawMyself() const override {
        float next = 0.0f;
        for (const auto& item : items) {
            std::string text;
            if (displayMethod) {
                text = displayMethod(item);
            } else if constexpr (std::is_same_v<T, std::string>) {
                text = item;
            } else if constexpr (requires { std::to_string(T{}); }) {
                text = std::to_string(item);
            } else {
                CPPFX_THROW(std::runtime_error, "No display method set for a non-standard type.");
            }

            if (vertical) {
                font.DrawText(text, xAnchor, yAnchor + next);
                next += font.GetFontSize() + padding;
            } else {
                font.DrawText(text, xAnchor + next, yAnchor);
                next += font.MeasureTextWidth(text) + padding;
            }
        }
    }

    /// Does nothing
    void DoFocusAction(float /*dt*/) override {
        return;
    }

    /** @brief Shows the items in a column. Default. */
    void SetVertical() {
        vertical = true;
    }
    /** @brief Shows the items in a row. */
    void SetHorizontal() {
        vertical = false;
    }
    /**
     *  @brief Sets whether the list should be vertical or horizontal.
     *  @param flag true - vertical, false - horizontal.
     */
    void SetVerticality(const bool& flag) {
        vertical = flag;
    }
    /** @returns true if the items are shown in a column */
    bool IsVertical() const {
        return vertical;
    }

    /**
     *  @brief Returns total width.
     *  @see Item::GetTotalWidth
     *  @returns width if vertical or empty, otherwise the length of every item (in string form) plus padding after each.
     *  @throws std::runtime_error if display method not set for a type that is not a string nor is able to use to_string.
     */
    float GetTotalWidth() const override {
        if (vertical || items.empty()) {
            return width;
        }
        float sum = 0.0f;
        for (const auto& item : items) {
            std::string text;
            if (displayMethod) {
                text = displayMethod(item);
            } else if constexpr (std::is_same_v<T, std::string>) {
                text = item;
            } else if constexpr (requires { std::to_string(T{}); }) {
                text = std::to_string(item);
            } else {
                CPPFX_THROW(std::runtime_error, "No display method set for a non-standard type - couldn't calculate width.");
            }
            sum += font.MeasureTextWidth(text) + padding;
        }
        return sum;
    }
    /**
     *  @brief Returns total height.
     *  @see Item::GetTotalHeight
     *  @returns height if horizontal or empty, otherwise font size times number of items plus padding between them.
     */
    float GetTotalHeight() const override {
        if (!vertical || items.empty()) {
            return height;
        }
        return (float)(items.size() - 1) * (padding + font.GetFontSize()) + font.GetFontSize();
    }

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID() {
        return "List";
    }

private:
    std::vector<T> items; ///< objects in the list
    std::function<std::string(const T&)> displayMethod; ///< how an item is turned into text; if unset, see the class description

    bool vertical = true; ///< whether the next item in the list will be next to or under the previous one
};

}

#endif // CPPFX_LIST_H
