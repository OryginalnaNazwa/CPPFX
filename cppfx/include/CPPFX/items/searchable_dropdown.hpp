#ifndef CPPFX_SEARCHABLE_DROPDOWN_H
#define CPPFX_SEARCHABLE_DROPDOWN_H

#include <cstddef>     // for size_t
#include <functional>  // for function
#include <string>      // for string
#include <vector>      // for vector
#include <raylib.h>

#include "../base_item.hpp"
#include "dropdown.hpp"
#include "text_field.hpp"

/**
 *  @file
 *  @brief Contains SearchableDropDown.
 */

namespace CPPFX {

/**
 *  @class SearchableDropDown
 *  @brief DropDown<std::string> with a search field.
 *  @details Typing into searchArea filters the list. By default a label stays if it starts with the typed text, see SetCustomSearch.
 */
class SearchableDropDown : public DropDown<std::string> {
public:
    EmbeddedTextField searchArea{this, "searchArea"}; ///< where the query is typed, shown instead of the header while open

    SearchableDropDown() : Item("SearchableDropDown") {
        searchArea.ClearText();
        searchArea.SetPromptText("Search");
        searchArea.Hide();
    }

    void DrawMyself() const override; ///< draws searchArea and the list while open, the header otherwise
    /** @details Filters the list and passes the input to searchArea. */
    void DoFocusAction(float dt) override;
    /** @details Picks the clicked row, or focuses searchArea. */
    void DoFocusAction(float dt, Vector2 mousePosition) override;
    /**
     *  @see Item::Focus
     *  @details Unrolls the dropdown and reveals searchArea. Arms the click-swallowing flag,
     *  unless the SearchableDropDown is set to focus searchArea immediately.
     */
    void Focus() override;
    /** @see Item::Defocus @details Clears and defocuses searchArea. */
    void Defocus() override;

    /** @see DropDown::SetX @details Moves searchArea. */
    void SetX(float x) override;
    /** @see DropDown::SetY @details Moves searchArea. */
    void SetY(float y) override;
    /** @see DropDown::SetWidth @details Resizes searchArea. */
    void SetWidth(float value) override;
    /** @see DropDown::SetHeight @details Resizes searchArea. */
    void SetHeight(float value) override;

    /// @name State
    /// As in Item, and applies to searchArea as well.
    ///@{
    void SetToWorld() override;
    void SetToScreen() override;
    void MakeVisible() override;
    void MakeInvisible() override;
    void SetVisible(bool flag) override;
    void MakeActive() override;
    void MakeInactive() override;
    void SetInactive(bool flag) override;
    ///@}

    /** @brief Sets the text margin, searchArea's included. */
    void SetTextMargin(float margin) override;

    /**
     *  @brief Makes searchArea take focus the moment the dropdown opens.
     *  @details The opening click falls through to searchArea, so the caret appears
     *  and the prompt text gives way at once - one click to start typing.
     */
    void ImmediatelyFocusSearchArea();
    /**
     *  @brief Makes the opening click only unroll the dropdown.
     *  @details The click that focuses the SearchableDropDown is swallowed, so searchArea stays
     *  unfocused and keeps showing its prompt text. A second click on the header
     *  focuses it for input. Default.
     */
    void SearchAreaFocusesOnSecondClick();
    /**
     *  @brief Sets whether the opening click is swallowed.
     *  @param should true - second click needed to type, false - searchArea focuses on open
     */
    void SearchAreaShouldFocusOnSecondClick(bool should);
    /**
     *  @brief Checks whether the opening click only unrolls the dropdown.
     *  @returns true if searchArea needs a second click, false if it focuses on open
     */
    bool DoesSearchAreaFocusOnSecondClick() const;

    /**
     *  @brief Sets how labels are matched against the typed text.
     *  @param search takes a label and the typed text, returns true if the label stays in the list. Empty to restore the default
     *  @note Not called while nothing is typed, every label stays then.
     */
    void SetCustomSearch(const std::function<bool(const std::string&, const std::string&)>& search);

    float GetListContentHeight() const override; ///< height of the filtered list.
    /**
     *  @brief Height of N items inside the list border.
     *  @details Header divider, rows, and the dividers between them. An empty
     *           dropdown still measures the header divider, so opening one
     *           shows a stub.
     *  @param number number of items in the list
     *  @returns height of the list
     */
    float GetListContentHeight(size_t number) const;

    void GetParts(std::vector<Item*>& out) override; ///< DropDown's, plus searchArea

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

private:
    /**
     * @brief Decides whether the label (first argument) belongs in the list based on the value of TextField (second argument).
     * @see DefaultSearch
     */
    std::function<bool(const std::string&, const std::string&)> customSearch;
    std::vector<size_t> filtered; ///< indices into valuesInOrder
    std::string lastQuery; ///< query filtered was made for
    bool filterDirty = true; ///< whether filtered has to be refilled, set by HandleChangedLabels
    bool opensOnSecondClick = true; ///< if true, the click that unrolls the dropdown doesn't reach searchArea

    void HandleChangedLabels() override; ///< DropDown's, plus filtering, right away if open

    void DrawList() const override; ///< DropDown's, but only the filtered rows
    void DrawFrame() const override; ///< DropDown's, but sized to the filtered rows

    void FilterList(); ///< refills filtered if the query or the labels changed
    bool DefaultSearch(const std::string& label, const std::string& query) const; ///< simple filter, checks whether the label begins with the query
};

}

#endif // CPPFX_SEARCHABLE_DROPDOWN_H
