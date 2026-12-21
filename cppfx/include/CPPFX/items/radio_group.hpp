#ifndef CPPFX_RADIO_GROUP_H
#define CPPFX_RADIO_GROUP_H

#include <cstddef>        // for size_t
#include <memory>         // for unique_ptr
#include <string>         // for string
#include <unordered_map>  // for unordered_map
#include <vector>         // for vector
#include <raylib.h>

#include "../base_item.hpp"
#include "../properties/alignment.hpp"
#include "../properties/callback.hpp"
#include "../properties/font.hpp"
#include "../mixins/padded.hpp"
#include "check_box.hpp"

/**
 *  @file
 *  @brief Contains RadioGroup.
 */

namespace CPPFX {

/**
 *  @class RadioGroup
 *  @brief Mutually exclusive group of RadioButtons
 */
class RadioGroup : public virtual Item, public virtual Padded {
public:
    void GetParts(std::vector<Item*>& out) override; ///< Item's, plus its buttons


    RadioGroup() : Item("RadioGroup"), Padded(), vertical(true), buttonMargin(5.0f), groups(1), needsOrdering(false) {colour.SetColour(BLANK);}

    void DrawMyself() const override;
    void DoFocusAction(float dt) override;
    void DoFocusAction(float dt, Vector2 mousePosition) override;
    void DoPassiveAction(float dt) override;

    void GetCallbacks(std::vector<Callback*>& out) override;
    void Dehover() override;
    void DoHoverAction(float dt, const Vector2 mousePosition) override;

    /**
     *  @brief Adds a button to the group.
     *  @details Presses it if it's the first one.
     *  @param label new button's label
     *  @throws std::invalid_argument if label is empty or if label already exists
     */
    void AddButton(const std::string& label);
    /**
     *  @brief Removes button with specified label.
     *  @param label label of the button to be deleted
     *  @throws std::runtime_error if there are no buttons
     *  @throws std::out_of_range if the button wasn't found
     */
    void RemoveButton(const std::string& label);
    void ChangeButtonLabel(const std::string& oldLabel, const std::string& newLabel);

    /**
     *  @brief Presses the given button
     *  @details Unpresses other buttons. Calls onChange if a new button was pressed.
     *  @param label label of the button to be pressed
     *  @throws std::runtime_error if there are no buttons
     *  @throws std::out_of_range if the button wasn't found
     */
    void PressButton(const std::string& label);
    /**
     *  @brief Checks whether the given button is pressed.
     *  @param label label of the button to be checked
     *  @returns State of the given button
     *  @throws std::runtime_error if there are no buttons
     *  @throws std::out_of_range if the button wasn't found
     */
    bool IsButtonPressed(const std::string& label) const;
    /**
     *  @brief Checks which button is currently pressed
     *  @returns Label of the currently pressed button.
     *  @throws std::runtime_error if none was found
     */
    std::string WhichButtonIsCurrentlyPressed() const;

    /**
     *  @brief Sets primary colour of the buttons.
     *  @details Only affects buttons already in the group.
     *  @param colour new colour
     *  @see CheckBox
     */
    void SetButtonsBackgroundColour(const Color& colour);
    /**
     *  @brief Sets pressed colour of the buttons.
     *  @details Only affects buttons already in the group.
     *  @param colour new colour
     *  @see CheckBox::pressedColour
     */
    void SetButtonsPressedColour(const Color& colour);
    /**
     *  @brief Sets both colours of the buttons.
     *  @details Convenience wrapper, just calls the two previous methods.
     *  @see SetButtonsBackgroundColour
     *  @see SetButtonsPressedColour
     */
    void SetButtonColours(const Color& backgroundColour, const Color& pressedColour);
    /**
     *  @brief Sets hover colour of the buttons.
     *  @details Only affects buttons already in the group.
     *  @param colour new colour
     *  @see Item::hoveredColour
     */
    void SetButtonsHoverColour(const Color& colour);
    /**
     *  @brief Turns on the buttons' default hover - swapping to the hover colour.
     *  @details On by default. Only affects buttons already in the group.
     */
    void EnableButtonsHover();
    /**
     *  @brief Turns off the buttons' hover.
     *  @details Only affects buttons already in the group.
     */
    void DisableButtonsHover();
    /**
     *  @brief Checks which button is under the cursor.
     *  @returns Label of the hovered button, empty if none.
     */
    std::string GetHoveredButton() const;
    /**
     *  @brief Sets label margins of the buttons.
     *  @param margin new value
     *  @throws std::invalid_argument if margin is negative
     *  @throws std::runtime_error if there are no buttons
     *  @see CheckBox::labelMargin
     */
    void SetLabelMargins(float margin);
    /**
     *  @brief Sets text margins of the buttons.
     *  @param margin new value
     *  @throws std::invalid_argument if margin is negative
     *  @throws std::runtime_error if there are no buttons
     *  @see TextItem::textMargin
     */
    void SetTextMargins(float margin);
    /**
     *  @brief Sets buttons' alignment.
     *  @details Only affects buttons already in the group.
     *  @param alignment new alignment.
     *  @see CheckBox::alignment
     */
    void SetButtonAlignment(Alignment::Alignments alignment);
    void SetButtonsFont(::Font font);
    void SetButtonsFont(const CPPFX::Font& font);

    void SetToVertical();
    void SetToHorizontal();
    void SetVerticality(bool flag);
    bool IsVertical() const;

    /**
     *  @brief Checks whether a button with such label already exists.
     *  @param label label to be checked
     *  @returns true if it exists
     */
    bool IsLabelTaken(const std::string& label) const;

    /**
     *  @brief Arranges the buttons.
     *  @details Gets called automatically on the first frame after getting dirty.
     */
    void SetButtonsPositions();
    /**
     *  @brief Expands width and height to fit the buttons.
     *  @details Called automatically in SetButtonsPositions. Calls onResize if dimension have changed.
     *  @throws std::runtime_error if there are no buttons.
     *  @see SetButtonsPositions
     */
    void ExpandToButtons();
    /**
     *  @brief Expands or shrinks width and height to fit the buttons.
     *  @details Calls onResize if dimension have changed.
     *  @throws std::runtime_error if there are no buttons.
     */
    void FitToButtons();

    /**
     *  @brief Sets the distance between button and the limits of the widget.
     *  @param distance the new value
     *  @throws std::invalid_argument if distance is negative
     */
    void SetButtonMargin(float distance);
    float GetButtonMargin() const;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

    void SetX(float x) override; ///< flags for ordering
    void SetY(float y) override; ///< flags for ordering

    /**
     *  @brief Sets the number of groups the buttons will be divided into.
     *  @param number the new number of columns or rows
     *  @throws std::invalid_argument if the number is less than 1
     */
    void SetGroupsNumber(int number);
    /**
     *  @brief Sets the number of columns the buttons will be divided into.
     *  @details Wrapper over groups, solely for convenience. Does the same.
     *  @see SetGroupsNumber
     */
    void SetColumnsNumber(int number);
    /**
     *  @brief Sets the number of rows the buttons will be divided into.
     *  @details Wrapper over groups, solely for convenience. Does the same.
     *  @see SetGroupsNumber
     */
    void SetRowsNumber(int number);
    /**
     *  @returns The number of groups the buttons will be divided into.
     */
    size_t GetGroupsNumber() const;
    /**
     *  @details Same as GetGroupsNumber.
     *  @returns The number of columns the buttons will be divided into.
     */
    size_t GetColumnsNumber() const;
    /**
     *  @details Same as GetGroupsNumber.
     *  @returns The number of rows the buttons will be divided into.
     */
    size_t GetRowsNumber() const;

private:
    std::unordered_map<std::string, std::unique_ptr<EmbeddedRadioButton>> buttons; ///< radio buttons
    std::vector<EmbeddedRadioButton*> buttonsInDrawingOrder;

    bool vertical; ///< whether the buttons will be arranged vertically or horizontally
    float buttonMargin; ///< distance from border to buttons (both x and y)
    size_t groups; ///< into how many groups will the buttons be divided (columns/rows)

    bool needsOrdering; ///< lazy ordering

    void UnpressButtons(); ///< unpresses all buttons in the group
};

}

#endif // CPPFX_RADIO_GROUP_H
