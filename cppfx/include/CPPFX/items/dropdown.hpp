#ifndef CPPFX_DROPDOWN_H
#define CPPFX_DROPDOWN_H

#include <algorithm>      // for remove_if, reverse, stable_sort, max, lexicographical_compare
#include <cctype>         // for isdigit, tolower
#include <cmath>          // for fmod
#include <concepts>       // for same_as
#include <cstddef>        // for size_t
#include <functional>     // for function, less
#include <stdexcept>      // for invalid_argument, out_of_range, runtime_error
#include <string>         // for string
#include <unordered_map>  // for unordered_map
#include <utility>        // for move, pair
#include <vector>         // for vector
#include <raylib.h>

#include "../macros.hpp"
#include "../base_item.hpp"
#include "../properties/alignment.hpp"
#include "../properties/border.hpp"
#include "../properties/colour.hpp"
#include "../properties/font.hpp"
#include "../bases/text_item.hpp"

/**
 *  @file
 *  @brief Contains DropDown.
 */

namespace CPPFX {

/**
 *  @class DropDown
 *  @brief A choice menu dropping down after a click.
 *  @details Template over the type of the stored values. Has border.
 *  @note You probably want to give it top priority, so the unrolled list draws over other items.
 */
template <typename T>
class DropDown : public TextItem {
public:
    /// TextItem's, plus header, list
    void GetProperties(std::vector<Property*>& out) override {
        TextItem::GetProperties(out);
        out.insert(out.end(), {&header, &list});
    }

    /**
     *  @brief Possible sorting/ordering methods
     */
    enum ORDER {
        insertion,
        reverseInsertion,
        alphabetic,
        alphabeticCaseInsensitive,
        reverseAlphabetic,
        reverseAlphabeticCaseInsensitive,
        natural, ///< item9 before item10
        reverseNatural,
        naturalCaseInsensitive,
        reverseNaturalCaseInsensitive,
        custom
    };

    struct Header : public Property {
        public:
        friend DropDown;

        OverrideColour colour{owner, MemberID("colour")};
        Colour dividerColour{owner, MemberID("dividerColour")};
        Border border{owner, MemberID("border")};
        OverrideFont font{owner, MemberID("font")};
        Colour hoveredColour{owner, MemberID("hoveredColour")};

        /**
         *  @brief Sets the thickness of the divider between the header and the list.
         *  @details Drawn in dividerColour, full width. 0 turns it off.
         *  @throws std::invalid_argument if thickness is negative
         */
        void SetDividerThickness(float thickness) {
            if (thickness < 0.0f) CPPFX_THROW_PROPERTY(std::invalid_argument, "Cannot set header divider thickness: cannot be negative.");
            headerDividerThickness = thickness;
        }
        float GetDividerThickness() const {
            return headerDividerThickness;
        }

        void SetHoverBlendFactor(float value) {
            hoverBlendFactor = value;
        }
        float GetHoverBlendFactor() const {
            return hoverBlendFactor;
        }

        /// Property's, plus colour, dividerColour, border, font and hoveredColour
        void GetProperties(std::vector<Property*>& out) override {
            Property::GetProperties(out);
            out.insert(out.end(), {&colour, &dividerColour, &border, &font, &hoveredColour});
        }

        bool operator==(const Header& other) const {
            return colour == other.colour && dividerColour == other.dividerColour && border == other.border && font == other.font
                && hoveredColour == other.hoveredColour && headerDividerThickness == other.headerDividerThickness
                && hoverBlendFactor == other.hoverBlendFactor;
        }

        private:
            Header(Item* o, const std::string& i) : Property("Header", o, i), headerDividerThickness(10.0f) { dividerColour.SetColour(BLACK); hoveredColour.BlendTo(GREY, 0.25f); }
            float headerDividerThickness;
            float hoverBlendFactor = 0.5f;
    } header{this, "header"};

    struct MenuList : public Property {
        public:
        friend DropDown;

        OverrideColour colour{owner, MemberID("colour")};
        Border border{owner, MemberID("border")};
        OverrideFont font{owner, MemberID("font")};
        Colour dividerColour{owner, MemberID("dividerColour")};
        Colour hoveredColour{owner, MemberID("hoveredColour")};

        /**
         *  @brief Sets the thickness of the dividers between list items.
         *  @details Only between items - none after the last one.
         *  @throws std::invalid_argument if thickness is negative
         */
        void SetDividerThickness(float thickness) {
            if (thickness < 0.0f) CPPFX_THROW_PROPERTY(std::invalid_argument, "Cannot set list divider thickness: cannot be negative.");
            dividerThickness = thickness;
        }
        float GetDividerThickness() const {
            return dividerThickness;
        }
        /**
         *  @brief Sets the height of a row in the unrolled list.
         *  @details Independent of the header's height.
         *  @throws std::invalid_argument if height is negative
         *  @note Prints a warning if height is below the list font's size (only when list.font is overridden).
         */
        void SetItemInListHeight(float height) {
            if (height < 0.0f) CPPFX_THROW_PROPERTY(std::invalid_argument, "Cannot set the height of the item in the list");
            if (font.IsOverridden() && height < font.GetFontSize()) CPPFX_WARN(Prefix() + "Height of the item in the list is smaller than the font's size.");
            listItemHeight = height;
        }
        float GetItemInListHeight() const {
            return listItemHeight;
        }

        /**
         *  @brief Sets how much will hover blend the colour towards hoveredColour
         */
        void SetHoverBlendFactor(float value) {
            hoverBlendFactor = value;
        }
        float GetHoverBlendFactor() const {
            return hoverBlendFactor;
        }

        /// Property's, plus colour, dividerColour, border, font and hoveredColour
        void GetProperties(std::vector<Property*>& out) override {
            Property::GetProperties(out);
            out.insert(out.end(), {&colour, &dividerColour, &border, &font, &hoveredColour});
        }

        bool operator==(const MenuList& other) const {
            return colour == other.colour && border == other.border && font == other.font && dividerColour == other.dividerColour
                && hoveredColour == other.hoveredColour && dividerThickness == other.dividerThickness
                && listItemHeight == other.listItemHeight && hoverBlendFactor == other.hoverBlendFactor;
        }

        private:
            MenuList(Item* o, const std::string& i) : Property("MenuList", o, i), dividerThickness(5.0f) { dividerColour.SetColour(BLACK); hoveredColour.BlendTo(GREY, 0.25f);}
            float dividerThickness; ///< seam between rows; none after the last one
            float listItemHeight = 50.0f;   ///< row height, independent of the header's
            float hoverBlendFactor = 0.5f; ///< used for hover on labels. hoveredColour is treated as base for blend.
    } list{this, "list"};

    DropDown() : Item("DropDown"), TextItem("DropDown"), order(insertion), currentLabel("") {
        list.SetItemInListHeight(height);
    }

    void DrawMyself() const override {
        DrawHeader();
        if (focused) DrawList();
        DrawFrame();
    }

    void DoFocusAction(float /*dt*/) override {
        return;
    }

    void DoPassiveAction(float /*dt*/) override {
        if (dirty) {
            Sort();
            dirty = false;
        }
        if (currentLabel == "" && !values.empty()) {
            currentLabel = valuesInOrder[0];
            currentValue = values.at(currentLabel); // explicit on purpose to avoid a callback on the first frame
            if (expandsToTextAutomatically) ExpandToText();
        }
    }

    void DoHoverAction(float /*dt*/, const Vector2 mousePosition) override {
        hoveredRow = (IsFocused() && AreRowsHighlighted()) ? GetIndexAt(mousePosition.y) : -1;
        headerHovered = IsHeaderHighlighted() && mousePosition.y < GetListTop();
    }

    void Dehover() override {
        TextItem::Dehover();
        hoveredRow = -1;
        headerHovered = false;
    }

    void DoHighlightHeader() {
        highlightHeader = true;
    }
    void DoNotHighlightHeader() {
        highlightHeader = false;
    }
    void SetHighlightingHeader(bool highlight) {
        highlightHeader = highlight;
    }
    bool IsHeaderHighlighted() const {
        return highlightHeader;
    }

    bool WasIClicked(Vector2 mousePosition) const override {
        if (!focused) return Item::WasIClicked(mousePosition);
        return mousePosition.x >= xAnchor && mousePosition.x <= xAnchor + width
            && mousePosition.y >= yAnchor
            && mousePosition.y <= GetListTop() + GetListContentHeight();
    }

    void Focus() override {
        TextItem::Focus();
        justOpened = true;
    }

    void DoFocusAction(float /*dt*/, Vector2 mousePosition) override {
        if (justOpened) { justOpened = false; return; }
        if (!WasIClicked(mousePosition)) { Defocus(); return; }
        if (mousePosition.y < GetListTop()) { Defocus(); return; }
        const int index = GetIndexAt(mousePosition.y);
        if (index >= 0) {
            const std::string label = valuesInOrder[index];
            SetCurrent(label);
            Defocus();
        } else if (values.empty()) {
            Defocus();
        }
    }

    /**
     *  @brief Inserts the value into the dropdown.
     *  @param label name under which the value will be displayed
     *  @param value the new value
     *  @throws std::invalid_argument if the label is empty
     *  @throws std::out_of_range if the label is taken.
     */
    void AddItem(const std::string& label, const T& value) {
        if (label == "") {
            CPPFX_WARN("Use space (' ') if you want to have it actually empty.");
            CPPFX_THROW(std::invalid_argument, "Cannot add item with empty label.");
        }
        if (IsLabelTaken(label)) {
            CPPFX_THROW(std::out_of_range, "Label already taken - cannot add a new item with the label " + label);
        }
        values.insert({label,value});
        valuesInOrder.push_back(label);
        insertionOrder.push_back(label);
        if (order != insertion) dirty = true;
    }

   /**
    *  @brief Inserts a value that is its own label.
    *  @note Only available for DropDown<std::string>.
    *  @see AddItem(const std::string&, const T&)
    */
    void AddItem(const std::string& label) requires std::same_as<T, std::string> {
        AddItem(label, label);
    }

    /**
     *  @brief Removes a value from the dropdown.
     *  @param label label for removal
     *  @throws std::out_of_range if there's no label in the dropdown.
     */
    void RemoveItem(const std::string& label) {
        if (IsLabelTaken(label)) {
            values.erase(label);
            valuesInOrder.erase(std::remove_if(valuesInOrder.begin(), valuesInOrder.end(),[&label](const std::string& lab) { return label == lab; }),valuesInOrder.end());
            insertionOrder.erase(std::remove_if(insertionOrder.begin(), insertionOrder.end(),[&label](const std::string& lab) { return label == lab; }),insertionOrder.end());
            labelToColour.erase(label);
            if (currentLabel == label) {
                currentLabel = "";
                currentValue = T{};
            }
        } else CPPFX_THROW(std::out_of_range, "No value with label " + label + " found - couldn't remove.");
    }

    /**
     *  @brief Replaces the old label with the new one.
     *  @details Doesn't change the value.
     *  @param oldLabel label to be replaced
     *  @param newLabel new label on that spot
     *  @throws std::out_of_range if there's no oldLabel.
     *  @throws std::invalid_argument if newLabel already exists.
     */
    void ChangeLabel(const std::string& oldLabel, const std::string& newLabel) {
        if (!IsLabelTaken(oldLabel)) {
            CPPFX_THROW(std::out_of_range, "No value with label " + oldLabel + " found - couldn't replace.");
        }
        if (IsLabelTaken(newLabel)) {
            CPPFX_THROW(std::invalid_argument, newLabel + " already is in the dropdown.");
        }
        if (newLabel == "") {
            CPPFX_WARN("Use space (' ') if you want to have it actually empty.");
            CPPFX_THROW(std::invalid_argument, "Cannot change label to an empty one.");
        }
        auto node = values.extract(oldLabel);
        node.key() = newLabel;
        values.insert(std::move(node));
        if (labelToColour.contains(oldLabel)) {
            auto colourNode = labelToColour.extract(oldLabel);
            colourNode.key() = newLabel;
            labelToColour.insert(std::move(colourNode));
        }
        for (auto& label : valuesInOrder) {
            if (label == oldLabel) {
                label = newLabel;
                break;
            }
        }
        for (auto& label : insertionOrder) {
            if (label == oldLabel) {
                label = newLabel;
                break;
            }
        }
        if (currentLabel == oldLabel) currentLabel = newLabel;
        if (expandsToTextAutomatically) ExpandToText();
        dirty = true;
    }

    /**
     *  @brief Changes a value on the specified key
     *  @param label the key
     *  @param newValue value that'll replace the current one
     *  @throws std::out_of_range if the label is not in the dropdown.
     */
    void ChangeValue(const std::string& label, const T& newValue) {
        if (IsLabelTaken(label)) {
            values.find(label)->second = newValue;
        } else CPPFX_THROW(std::out_of_range, "No key " + label + " found.");
    }

    /**
    *  @brief Changes a value that is its own label.
    *  @note Only available for DropDown<std::string>.
    *  @see ChangeValue(std::string, T)
    */
    void ChangeValue(const std::string& label) requires std::same_as<T, std::string> {
        ChangeValue(label, label);
    }

    /**
     *  @brief Gets a value from the label.
     *  @param label the key
     *  @return the value from the specified key
     *  @throws std::out_of_range if there's no such label in dropdown
     */
    T GetValue(const std::string& label) const {
        if (IsLabelTaken(label)) {
            return values.at(label);
        } else CPPFX_THROW(std::out_of_range, "No key " + label + " found.");
    }

    /**
     *  @brief Returns the currently picked value.
     *  @throws std::runtime_error if there is no current value.
     */
    T GetCurrentValue() const {
        if (currentLabel == "") {
            CPPFX_THROW(std::runtime_error, "No current value");
        }
        return currentValue;
    }

    /**
     *  @brief Returns the currently picked label.
     *  @throws std::runtime_error if nothing is picked.
     */
    const std::string& GetCurrentLabel() const {
        if (currentLabel == "") {
            CPPFX_THROW(std::runtime_error, "No current label");
        }
        return currentLabel;
    }

    /**
     *  @brief Returns current label and value.
     *  @throws std::runtime_error if nothing is picked.
     */
    std::pair<std::string, T> GetCurrentChoice() const {
        if (currentLabel == "") {
            CPPFX_THROW(std::runtime_error, "No current pick");
        }
        return {currentLabel, currentValue};
    }

    /**
     *   @brief Returns the current pick.
     *   @details Same as GetCurrentLabel(). Label and value are the same when
     *            added with AddItem(label).
     *   @note Only available for DropDown<std::string>.
     *   @throws std::runtime_error if there is no current pick.
     *   @see GetCurrentChoice
     */
    const std::string& GetCurrent() const requires std::same_as<T, std::string> {
        return GetCurrentLabel();
    }

    /**
     *  @brief Sets current label and value to another item based on label.
     *  @details Calls onChange if a new label was selected.
     *  @param label name of the item to be set to.
     *  @throws std::out_of_range if no label found
     */
    void SetCurrent(const std::string& label) {
        if (IsLabelTaken(label)) {
            if (currentLabel != label) onChange.Arm();
            currentLabel = label;
            currentValue = values.at(currentLabel);
        } else CPPFX_THROW(std::out_of_range, "No key " + label + " found.");
        if (expandsToTextAutomatically) ExpandToText();
    }

    /**
     *  @brief Checks whether the label already exists.
     *  @param label label which existence will be checked
     *  @returns true if label is already in the dropdown
     */
    bool IsLabelTaken(const std::string& label) const {
        return values.contains(label);
    }

    /**
     *  @brief Header height, plus the list while open.
     *  @see Item::GetTotalHeight
     */
    float GetTotalHeight() const override {
        if (!IsFocused()) return Item::GetTotalHeight();
        return Item::GetTotalHeight() + GetTotalListHeight();
    }
    /**
     *  @brief Width plus the thicker of the header and list borders, on both sides.
     *  @see Item::GetTotalWidth
     */
    float GetTotalWidth() const override {
        return Item::GetTotalWidth() + (2.0f * (header.border.GetThickness() > list.border.GetThickness() ? header.border.GetThickness() : list.border.GetThickness()));
    }

    /** @brief Labels in the order they are drawn. */
    std::vector<std::string> GetLabelsInOrder() const {
        return valuesInOrder;
    }

    /**
     *  @brief Sorts the labels by the current order.
     *  @details Called automatically on the next frame after a change.
     *  @throws std::runtime_error if the order is custom and no comparator is set.
     */
    void Sort() {
        if (order == ORDER::insertion || order == ORDER::reverseInsertion) {
            valuesInOrder = insertionOrder;
            if (order == ORDER::reverseInsertion)
                std::reverse(valuesInOrder.begin(), valuesInOrder.end());
            return;
        }

        std::function<bool(const std::string&, const std::string&)> cmp;
        bool rev = false;

        switch (order) {
            case ORDER::alphabetic:                       cmp = std::less<std::string>{}; break;
            case ORDER::reverseAlphabetic:                cmp = std::less<std::string>{}; rev = true; break;
            case ORDER::alphabeticCaseInsensitive:        cmp = CaseInsensitiveLess; break;
            case ORDER::reverseAlphabeticCaseInsensitive: cmp = CaseInsensitiveLess; rev = true; break;
            case ORDER::natural:                          cmp = NaturalLess; break;
            case ORDER::reverseNatural:                   cmp = NaturalLess; rev = true; break;
            case ORDER::naturalCaseInsensitive:           cmp = NaturalLessCaseInsensitive; break;
            case ORDER::reverseNaturalCaseInsensitive:    cmp = NaturalLessCaseInsensitive; rev = true; break;
            case ORDER::custom:                           if (!customSort) { CPPFX_THROW(std::runtime_error, "No custom sorting method set"); } cmp = customSort; break;
            default: return;
        }

        std::stable_sort(valuesInOrder.begin(), valuesInOrder.end(), cmp);
        if (rev) std::reverse(valuesInOrder.begin(), valuesInOrder.end());
    }

    /** @brief Sets the sorting order. Applied on the next frame. */
    void SetOrder(DropDown::ORDER orderType) {
        order = orderType;
        dirty = true;
    }

    DropDown::ORDER GetOrder() const {
        return order;
    }

    /** @brief Sets the comparator used by ORDER::custom. */
    void SetCustomSort(const std::function<bool(const std::string&, const std::string&)>& custom) {
        customSort = custom;
    }

    /**
     *  @see TextItem::ExpandToText
     *  @details Measures currentLabel. Also grows the list's row height to fit it.
     */
    virtual void ExpandToText() override {
        bool wasArmed = onChange.IsArmed();
        TextItem::SetText(currentLabel);
        TextItem::ExpandToText();
        if (!wasArmed) onChange.Disarm(); // don't arm callback here
        const CPPFX::Font& rowFont = list.font.IsOverridden() ? list.font.GetOverride() : font;
        const float rowNeeds = rowFont.GetInkSize(currentLabel).y + (2.0f * textMargin);
        if (rowNeeds > list.GetItemInListHeight()) list.SetItemInListHeight(rowNeeds);
    }
    /**
     *  @see TextItem::FitToText
     *  @details Measures currentLabel. Also sets the list's row height to fit it.
     */
    void FitToText() override {
        bool wasArmed = onChange.IsArmed();
        TextItem::SetText(currentLabel);
        TextItem::FitToText();
        if (!wasArmed) onChange.Disarm();
        const CPPFX::Font& rowFont = list.font.IsOverridden() ? list.font.GetOverride() : font;
        const float rowNeeds = rowFont.GetInkSize(currentLabel).y + (2.0f * textMargin);
        list.SetItemInListHeight(rowNeeds);
    }

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID() {
        return "DropDown";
    }

    /**
     *  @brief Gives one label its own background colour, overriding list.colour.
     *  @note Prints a warning if the label isn't in the dropdown. The colour is
     *        still stored and applies if the label is added later.
     */
    void SetColourToLabel(const std::string& label, const Colour& colour) {
        if (!IsLabelTaken(label)) CPPFX_WARN("Label " + label + " is not in the " + GetFxID() + " " + GetID());
        if (labelToColour.contains(label)) {
            labelToColour.at(label) = colour;
        } else {
            labelToColour.insert({label, colour});
        }
    }
    /**
     *  @brief Drops a label's colour, returning that row to list.colour.
     *  @note Prints a warning if the label had no colour set.
     */
    void RemoveColourFromLabel(const std::string& label) {
        if (labelToColour.contains(label)) {
            labelToColour.erase(label);
        } else {
            CPPFX_WARN("No colour was set to this label: " + label + " in the " + GetFxID() + " " + GetID());
        }
    }
    /** @brief Drops every per-label colour. Labels themselves are untouched. */
    void ClearColoursFromLabels() {
        labelToColour.clear();
    }
    /** @details Labels with no colour of their own are absent from the map. */
    const std::unordered_map<std::string, Colour>& GetColoursToLabels() const {
        return labelToColour;
    }

    /** @brief Combined height of the rows alone - no dividers, no borders. */
    float GetRowsHeight() const {
        return (float)(GetNumberOfItems()) * list.GetItemInListHeight();
    }
    /** @brief Number of items. The header shows one of them rather than being one. */
    size_t GetNumberOfItems() const {
        return values.size();
    }
    /** @brief Content height plus the list border on both sides. */
    float GetTotalListHeight() const {
        return GetListContentHeight() + (2.0f * list.border.GetThickness());
    }
    /**
     *  @brief Height of everything inside the list border.
     *  @details Header divider, rows, and the dividers between them. An empty
     *           dropdown still measures the header divider, so opening one
     *           shows a stub.
     */
    virtual float GetListContentHeight() const {
        if (values.empty()) return header.GetDividerThickness();
        return header.GetDividerThickness() + (float)valuesInOrder.size() * list.GetItemInListHeight() + (float)(values.size() - 1) * list.GetDividerThickness();
    }

    /** @brief Top of the list, where the header divider starts. */
    float GetListTop() const {
        return yAnchor + height + header.border.GetThickness() + list.border.GetThickness();
    }
    /** @brief Distance from one row's top to the next. */
    float GetRowPitch() const {
        return list.GetItemInListHeight() + list.GetDividerThickness();
    }
    /**
     *  @brief Index of the row at a given y.
     *  @returns index into GetLabelsInOrder, or -1 if y is on the header
     *           divider, on a divider between rows, or past the list.
     */
    int GetIndexAt(float y) const {
        if (values.empty()) return -1;
        const float rowsTop = GetListTop() + header.GetDividerThickness();
        if (y < rowsTop) return -1;
        const float offset = y - rowsTop;
        const int index = (int)(offset / GetRowPitch());
        if (index < 0 || index >= (int)values.size()) return -1;
        if (fmod(offset, GetRowPitch()) >= list.GetItemInListHeight()) return -1;
        return index;
    }

    void DoHighlightRows() {
        highlightRows = true;
    }
    void DoNotHighlightRows() {
        highlightRows = false;
    }
    void SetHighlightingRows(bool highlight) {
        highlightRows = highlight;
    }
    bool AreRowsHighlighted() const {
        return highlightRows;
    }

protected:
    std::unordered_map<std::string, T> values;      ///< source of truth: every label and the value it stands for
    std::vector<std::string> valuesInOrder;         ///< labels as drawn, top to bottom; rebuilt by Sort
    std::vector<std::string> insertionOrder;        ///< labels in the order they arrived, so insertion order survives sorting
    ORDER order;                                    ///< how valuesInOrder is arranged
    std::string currentLabel;                       ///< the pick shown in the header; empty means nothing picked yet
    T currentValue;                                 ///< value behind currentLabel, kept alongside it to avoid a lookup per frame
    bool dirty = false;                             ///< lazy sorting - set on insert or reorder, consumed by DoPassiveAction
    std::function<bool(const std::string&, const std::string&)> customSort; ///< comparator for ORDER::custom
    bool justOpened = false;                        ///< swallows the click that opened the list
    std::unordered_map<std::string, Colour> labelToColour; ///< per-row background overrides; labels absent from here use list.colour
    bool highlightRows = true; ///< are rows highlighted under hover
    int hoveredRow = -1;
    bool highlightHeader = true; ///< is the header highlighted under hover
    bool headerHovered = false;

    /** @brief Draws the header - background, current pick, and its border. */
    virtual void DrawHeader() const {
        Colour c = header.colour.IsOverridden() ? header.colour.GetOverride() : colour;
        if (headerHovered) c.BlendTo(header.hoveredColour, header.GetHoverBlendFactor());
        DrawRectangleRec(::Rectangle{xAnchor, yAnchor, width, height}, c.GetColour());
        if (!currentLabel.empty()) {
            if (header.font.IsOverridden()) DrawAlignedText(Alignment::CENTRE, currentLabel, header.font.GetOverride());
            else DrawAlignedText(Alignment::CENTRE, currentLabel, font);
        }
        header.border.DrawMyself(xAnchor, yAnchor, width, height);
    }

    /**
     *  @brief Draws the unrolled list - divider, rows, and the list border.
     *  @details Advances by GetRowPitch, the same figure GetIndexAt divides by,
     *           so what is drawn and what is clickable cannot drift apart.
     */
    virtual void DrawList() const {
        float yCurrent = GetListTop();
        Color drawColour = colour.GetColour();
        if (list.colour.IsOverridden()) drawColour = list.colour.GetColour();
        CPPFX::Font drawFont = font;
        if (list.font.IsOverridden()) drawFont = list.font.GetOverride();

        DrawRectangleRec(::Rectangle{xAnchor, yCurrent, width, header.GetDividerThickness()}, header.dividerColour.GetColour());
        yCurrent += header.GetDividerThickness();

        for (size_t i = 0; i < valuesInOrder.size(); ++i) {
            const std::string& label = valuesInOrder[i];
            Color rowColour = labelToColour.contains(label)
                                  ? labelToColour.at(label).GetColour()
                                  : drawColour;
            if ((int)i == hoveredRow) {
                rowColour = Colour::Blend(rowColour, list.hoveredColour.GetColour(), list.GetHoverBlendFactor());
            }

            DrawRectangleRec(::Rectangle{xAnchor, yCurrent, width, list.GetItemInListHeight()}, rowColour);
            DrawAlignedText(Alignment::CENTRE, label, drawFont,
                            xAnchor + textMargin, yCurrent + textMargin,
                            width - (2.0f * textMargin),
                            list.GetItemInListHeight() - (2.0f * textMargin));

            if (i + 1 < valuesInOrder.size()) {
                DrawRectangleRec(::Rectangle{xAnchor, yCurrent + list.GetItemInListHeight(), width, list.GetDividerThickness()}, list.dividerColour.GetColour());
            }
            yCurrent += GetRowPitch();
        }

        list.border.DrawMyself(xAnchor, GetListTop(), width, GetListContentHeight());
    }

    /** @brief Draws the outer border around the header and, when open, the list. */
    virtual void DrawFrame() const {
        const float outer = std::max(header.border.GetThickness(), list.border.GetThickness());
        const float listSpan = focused
                             ? GetListContentHeight() + (2.0f * list.border.GetThickness())
                             : 0.0f;
        border.DrawMyself(xAnchor - outer, yAnchor - header.border.GetThickness(),
                          width + (2.0f * outer),
                          height + (2.0f * header.border.GetThickness()) + listSpan);
    }

    /// Natural comparison; key maps each non-digit character before comparing.
    template <typename Key>
    static bool NaturalLessBy(const std::string& a, const std::string& b, Key key) {
        size_t i = 0, j = 0;
        while (i < a.size() && j < b.size()) {
            if (std::isdigit((unsigned char)a[i]) && std::isdigit((unsigned char)b[j])) {
                // skip leading zeros
                size_t iStart = i, jStart = j;
                while (i < a.size() && a[i] == '0') ++i;
                while (j < b.size() && b[j] == '0') ++j;

                size_t iNum = i, jNum = j;
                while (i < a.size() && std::isdigit((unsigned char)a[i])) ++i;
                while (j < b.size() && std::isdigit((unsigned char)b[j])) ++j;

                size_t iLen = i - iNum, jLen = j - jNum;
                if (iLen != jLen) return iLen < jLen;          // fewer digits = smaller
                int cmp = a.compare(iNum, iLen, b, jNum, jLen); // same length: lexical works
                if (cmp != 0) return cmp < 0;

                // equal numerically: fewer leading zeros sorts first, as a tiebreak
                if ((iNum - iStart) != (jNum - jStart)) {
                    return (iNum - iStart) < (jNum - jStart);
                }
            } else {
                const auto ka = key((unsigned char)a[i]), kb = key((unsigned char)b[j]);
                if (ka != kb) return ka < kb;
                ++i; ++j;
            }
        }
        return (a.size() - i) < (b.size() - j);
    }

    static bool NaturalLess(const std::string& a, const std::string& b) {
        return NaturalLessBy(a, b, [](unsigned char c) { return c; });
    }

    static bool NaturalLessCaseInsensitive(const std::string& a, const std::string& b) {
        return NaturalLessBy(a, b, [](unsigned char c) { return std::tolower(c); });
    }

    static bool CaseInsensitiveLess(const std::string& a, const std::string& b) {
        return std::lexicographical_compare(
            a.begin(), a.end(), b.begin(), b.end(),
            [](unsigned char c1, unsigned char c2) {
                return std::tolower(c1) < std::tolower(c2);
            });
    }

private:
    /**
     *  @details Text is internal here - it mirrors currentLabel for measuring only.
     *  Hides TextItem's text interface into private, the same way Embedded does.
     *  @see DropDown::GetCurrentLabel
     *  @see DropDown::SetCurrent
     */
    void SetText(const std::string& text) override { TextItem::SetText(text); }
    void ClearText() override { TextItem::ClearText(); }
    const std::string& GetText() const override { return TextItem::GetText(); }
};

}

#endif // CPPFX_DROPDOWN_H
