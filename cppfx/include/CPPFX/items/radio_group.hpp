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


    RadioGroup() : Item("RadioGroup") {colour.SetColour(BLANK);}

    void DrawMyself() const override;
    void DoFocusAction(float dt) override; ///< does nothing
    void DoFocusAction(float dt, Vector2 mousePosition) override; ///< presses the clicked button; calls onChange if it was a new one
    void DoPassiveAction(float dt) override; ///< arranges the buttons if needed

    void GetCallbacks(std::vector<Callback*>& out) override; ///< Item's, plus onHover and onDehover of the buttons
    void Dehover() override; ///< also dehovers the buttons
    void DoHoverAction(float dt, const Vector2 mousePosition) override; ///< hovers the button under the cursor

    /**
     *  @brief Adds a button to the group.
     *  @details Presses it if it's the first one. Its hover colour is turned on.
     *  @param label new button's label
     *  @throws std::invalid_argument if label is empty or if label already exists
     */
    void AddButton(const std::string& label);
    /**
     *  @brief Removes button with specified label.
     *  @details If it was pressed, presses the first of the remaining ones.
     *  @param label label of the button to be deleted
     *  @throws std::runtime_error if there are no buttons
     *  @throws std::out_of_range if the button wasn't found
     */
    void RemoveButton(const std::string& label);
    /**
     *  @brief Changes a button's label.
     *  @param oldLabel label to be replaced
     *  @param newLabel new label of that button
     *  @throws std::runtime_error if there are no buttons
     *  @throws std::out_of_range if the button wasn't found
     *  @throws std::invalid_argument if newLabel is empty or already exists
     */
    void ChangeButtonLabel(const std::string& oldLabel, const std::string& newLabel);

    /**
     *  @brief Presses the given button
     *  @details Unpresses other buttons. Doesn't call the group's onChange - only clicks do.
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
     *  @throws std::runtime_error if there are no buttons
     *  @see CheckBox
     */
    void SetButtonsBackgroundColour(const Color& colour);
    /**
     *  @brief Sets pressed colour of the buttons.
     *  @details Only affects buttons already in the group.
     *  @param colour new colour
     *  @throws std::runtime_error if there are no buttons
     *  @see CheckBox::pressedColour
     */
    void SetButtonsPressedColour(const Color& colour);
    /**
     *  @brief Sets both colours of the buttons.
     *  @details Convenience wrapper, just calls the two previous methods.
     *  @param backgroundColour new primary colour
     *  @param pressedColour new pressed colour
     *  @throws std::runtime_error if there are no buttons
     *  @see SetButtonsBackgroundColour
     *  @see SetButtonsPressedColour
     */
    void SetButtonColours(const Color& backgroundColour, const Color& pressedColour);
    /**
     *  @brief Sets hover colour of the buttons.
     *  @details Only affects buttons already in the group.
     *  @param colour new colour
     *  @throws std::runtime_error if there are no buttons
     *  @see Item::hoveredColour
     */
    void SetButtonsHoverColour(const Color& colour);
    /**
     *  @brief Turns on the buttons' default hover - swapping to the hover colour.
     *  @details On by default. Only affects buttons already in the group.
     *  @throws std::runtime_error if there are no buttons
     */
    void EnableButtonsHover();
    /**
     *  @brief Turns off the buttons' hover.
     *  @details Only affects buttons already in the group.
     *  @throws std::runtime_error if there are no buttons
     */
    void DisableButtonsHover();
    /**
     *  @brief Checks which button is under the cursor.
     *  @returns Label of the hovered button, empty if none.
     *  @throws std::runtime_error if there are no buttons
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
     *  @throws std::runtime_error if there are no buttons
     *  @see CheckBox::alignment
     */
    void SetButtonAlignment(Alignment::Alignments alignment);
    /**
     *  @brief Sets the loaded font of the buttons.
     *  @details Size, spacing and colour stay as they were. Only affects buttons already in the group.
     *  @param font new font
     *  @throws std::runtime_error if there are no buttons
     *  @throws std::invalid_argument if the font is not loaded correctly
     */
    void SetButtonsFont(::Font font);
    /**
     *  @brief Sets font of the buttons.
     *  @details Copies all settings: loaded font, size, spacing, colour. Only affects buttons already in the group.
     *  @param font new font
     *  @throws std::runtime_error if there are no buttons
     */
    void SetButtonsFont(const CPPFX::Font& font);

    void SetToVertical(); ///< arranges the buttons in columns. Default
    void SetToHorizontal(); ///< arranges the buttons in rows
    /**
     *  @brief Sets whether the buttons are arranged vertically or horizontally.
     *  @param flag true - in columns, false - in rows
     */
    void SetVerticality(bool flag);
    bool IsVertical() const; ///< true if the buttons are arranged in columns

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
     *  @details Called automatically in SetButtonsPositions. Calls onResize if dimensions have changed.
     *  @throws std::runtime_error if there are no buttons.
     *  @see SetButtonsPositions
     */
    void ExpandToButtons();
    /**
     *  @brief Expands or shrinks width and height to fit the buttons.
     *  @details Calls onResize if dimensions have changed.
     *  @throws std::runtime_error if there are no buttons.
     */
    void FitToButtons();

    /**
     *  @brief Sets the distance between button and the limits of the widget.
     *  @param distance the new value
     *  @throws std::invalid_argument if distance is negative
     */
    void SetButtonMargin(float distance);
    float GetButtonMargin() const; ///< distance between the buttons and the limits of the widget

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

    void SetX(float x) override; ///< flags for ordering
    void SetY(float y) override; ///< flags for ordering

    /**
     *  @brief Sets the number of groups the buttons will be divided into.
     *  @details Groups are columns when vertical and rows when horizontal.
     *  @param number the new number of columns or rows
     *  @throws std::invalid_argument if the number is less than 1
     */
    void SetGroupsNumber(int number);
    /**
     *  @brief Sets the number of columns the buttons will be divided into.
     *  @details Wrapper over groups, solely for convenience. Does the same.
     *  @param number the new number of columns
     *  @throws std::invalid_argument if the number is less than 1
     *  @see SetGroupsNumber
     */
    void SetColumnsNumber(int number);
    /**
     *  @brief Sets the number of rows the buttons will be divided into.
     *  @details Wrapper over groups, solely for convenience. Does the same.
     *  @param number the new number of rows
     *  @throws std::invalid_argument if the number is less than 1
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
    std::unordered_map<std::string, std::unique_ptr<EmbeddedRadioButton>> buttons; ///< buttons by label
    std::vector<EmbeddedRadioButton*> buttonsInDrawingOrder; ///< the same buttons, in the order they were added

    size_t groups = 1; ///< into how many groups will the buttons be divided (columns/rows)
    float buttonMargin = 5.0f; ///< distance from border to buttons (both x and y)
    bool vertical = true; ///< whether the buttons will be arranged vertically or horizontally
    bool needsOrdering = false; ///< lazy ordering

    void UnpressButtons(); ///< unpresses all buttons in the group
};

}

#endif // CPPFX_RADIO_GROUP_H
