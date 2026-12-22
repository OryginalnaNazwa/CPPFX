#ifndef CPPFX_COMBO_BOX_H
#define CPPFX_COMBO_BOX_H

#include <string>    // for string
#include <vector>    // for vector
#include <raylib.h>

#include "../base_item.hpp"
#include "../properties/callback.hpp"
#include "dropdown.hpp"
#include "text_field.hpp"

/**
 *  @file
 *  @brief Contains ComboBox.
 */

namespace CPPFX {

/**
 *  @class ComboBox
 *  @brief DropDown<std::string> you can add items to.
 *  @details Type into addArea and press Enter to add a label and pick it. An added label is also its value.
 */
class ComboBox : public DropDown<std::string> {
public:
    void GetParts(std::vector<Item*>& out) override; ///< DropDown's, plus addArea

    EmbeddedTextField addArea{this, "addArea"}; ///< where new labels are typed, shown instead of the header while open

    ComboBox() : Item("ComboBox") {
        addArea.ClearText();
        addArea.SetPromptText("Add new item");
        addArea.Hide();
    }

    Callback onCommit{this, "onCommit"}; ///< Launches when addArea's text is submitted, also if it was already a label

    void DrawMyself() const override; ///< draws addArea and the list while open, the header otherwise
    /** @details Passes the input to addArea. Enter adds its text to the list. */
    void DoFocusAction(float dt) override;
    /** @details Picks the clicked row, or focuses addArea. */
    void DoFocusAction(float dt, Vector2 mousePosition) override;

    /** @see DropDown::SetX @details Moves addArea. */
    void SetX(float x) override;
    /** @see DropDown::SetY @details Moves addArea. */
    void SetY(float y) override;
    /** @see DropDown::SetWidth @details Resizes addArea. */
    void SetWidth(float value) override;
    /** @see DropDown::SetHeight @details Resizes addArea. */
    void SetHeight(float value) override;

    /// @name State
    /// As in Item, and applies to addArea as well.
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

    /**
     *  @see Item::Focus
     *  @details Unrolls the dropdown and reveals addArea. Arms the click-swallowing flag,
     *  unless the ComboBox is set to focus addArea immediately.
     */
    void Focus() override;
    /** @see Item::Defocus @details Clears and defocuses addArea. */
    void Defocus() override;

    /** @brief Sets the text margin, addArea's included. */
    void SetTextMargin(float margin) override;

    /**
     *  @brief Makes addArea take focus the moment the dropdown opens.
     *  @details The opening click falls through to addArea, so the caret appears
     *  and the prompt text gives way at once - one click to start typing.
     */
    void ImmediatelyFocusAddArea();
    /**
     *  @brief Makes the opening click only unroll the dropdown.
     *  @details The click that focuses the ComboBox is swallowed, so addArea stays
     *  unfocused and keeps showing its prompt text. A second click on the header
     *  focuses it for input. Default.
     */
    void AddAreaFocusesOnSecondClick();
    /**
     *  @brief Sets whether the opening click is swallowed.
     *  @param should true - second click needed to type, false - addArea focuses on open
     *  @see ComboBox::ImmediatelyFocusAddArea
     *  @see ComboBox::AddAreaFocusesOnSecondClick
     */
    void AddAreaShouldFocusOnSecondClick(bool should);
    /**
     *  @brief Checks whether the opening click only unrolls the dropdown.
     *  @returns true if addArea needs a second click, false if it focuses on open
     */
    bool DoesAddAreaFocusOnSecondClick() const;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

private:
    void CommitAddArea(); ///< adds addArea's text as an item if it's new, picks it and closes the dropdown

    void GetCallbacks(std::vector<Callback*>& out) override; ///< DropDown's, plus onCommit

    bool opensOnSecondClick = true; ///< if true, the click that unrolls the dropdown doesn't reach addArea
};

}

#endif // CPPFX_COMBO_BOX_H
