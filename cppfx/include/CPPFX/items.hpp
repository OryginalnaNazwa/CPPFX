#ifndef ITEMS_H
#define ITEMS_H

#include <cstddef>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <concepts>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <vector>
#include <raylib.h>
#include <limits>

#include "base_item.hpp"
#include "bases.hpp"
#include "mixins.hpp"
#include "properties.hpp"

/**
 *  @file
 *  @brief Contains the widgets.
 */

namespace CPPFX {

// --- Text Items ---

/**
 *  @class Label
 *  @brief A simple text displayer.
 *  @details Displays the text. Position is based on alignment. Default alignment is CENTRE. Has border. By default doesn't consume clicks.
 */
class Label : public TextItem {
public:

    Alignment alignment;

    Label() : Item("Label"), TextItem("Label"), alignment(Alignment::CENTRE) {colour.SetColour(BLANK); LetClicksThrough();}

    /**
     *  @brief Draws a rectangle and text in it.
     */
    void DrawMyself() const override;
    /**
     *  @brief Defocuses immediately.
     */
    void DoFocusAction(float dt) override;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

};

/**
 *  @class TextField
 *  @brief Allows user to enter text into the field.
 *  @details Displays the text and allows input when focused. Has border. Has different font object for prompt.
 */
class TextField : public TextItem {
public:
    using TextItem::Truncate;
    using TextItem::DrawAlignedText;

    Font promptFont; ///< font of the prompt text, mostly here for its colour

    TextField() : Item("TextField"), TextItem("TextField"), promptFont(height / 4.0f, GRAY), promptText("Text goes here...") {ClearText();}

    Callback onSubmit{"onSubmit"}; ///< Launches when enter is pressed

    /**
     *  @brief Draws the text field.
     *  @details Draws the box. If it's empty, draws prompt text in prompt font.
     *           Draws the text otherwise. If focused, draws the blinking caret.
     */
    void DrawMyself() const override;
    /**
     *  @brief Handles text input.
     *  @details Pressing enter submits the text, defocusing TextField, which also calls onSubmit.
     *           Pressing backspace removes one character, holding it down removes more. Both call onChange.
     *           Keyboard input is added to the text otherwise, which calls onChange.
     */
    void DoFocusAction(float dt) override;
    void Defocus() override;

    void SetText(const std::string& text) override; ///< moves the caret
    void ClearText() override; ///< moves the caret

    /**
     *  @brief Sets the text shown while the field is empty and unfocused.
     *  @param text new prompt text
     */
    void SetPromptText(const std::string& text);
    void ClearPromptText();
    const std::string& GetPromptText() const;
    bool IsPromptTextEmpty() const;

    /** @brief Sets the key that submits the text and defocuses.*/
    void SetSubmitKey(int key);
    /** @brief Restores the submit key to KEY_ENTER. */
    void RestoreSubmitKey();

    /**
     *  @brief Sets how long the caret stays visible in each blink.
     *  @param time in seconds, default 0.5
     *  @throws std::invalid_argument if time is not positive, NaN or infinite
     */
    void SetCaretShownTime(float time);
    float GetCaretShownTime() const;
    /**
     *  @brief Sets how long the caret stays hidden in each blink.
     *  @param time in seconds, default 0.5. 0 turns blinking off.
     *  @throws std::invalid_argument if time is negative, NaN or infinite
     */
    void SetCaretHiddenTime(float time);
    float GetCaretHiddenTime() const;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

    /**
     *  @see TextItem::Truncate
     *  @details Leaves room for the caret.
     */
    virtual std::string Truncate(const std::string& text, const CPPFX::Font& font, float maxWidth) const override;

protected:
    std::string promptText; ///< string displayed when the text is empty
    float caretShownTime = 0.5f; ///< in seconds
    float caretHiddenTime = 0.5f; ///< in seconds
    size_t caretPosition = 0;
    size_t firstVisible = 0; ///< first character shown while focused - scrolls to keep the caret visible
    int key_submit = KEY_ENTER; ///< the key that submits and defocuses the field. Default: KEY_ENTER

    void GetCallbacks(std::vector<Callback*>& out) override;

    /**
     *  @brief Draws the blinking cursor.
     */
    void DrawCaret(const std::string& truncated) const;
    void UpdateScroll();
    size_t VisibleEnd(size_t first) const; ///< one past the last character shown when the window starts at first
    float GetEditWidth() const;
        /**
     *  @brief Returns the characters in [from, to) as they are displayed.
     *  @details The text itself by default. Overridden by PasswordField to return masks.
     */
    virtual std::string ShownFromTo(size_t from, size_t to) const;
};

/**
 *  @class EmbeddedTextField
 *  @brief TextField used as a part of composite widgets.
 *  @see Embedded
 */
class EmbeddedTextField : public TextField, public virtual Embedded {
public:
    friend class ComboBox;
    friend class SearchableDropDown;

    void DoFocusAction(float dt) override;

protected:
    EmbeddedTextField() : Item("EmbeddedTextField"), Embedded(), TextField() { DoNotExpandToTextAutomatically(); }
};

/**
 *  @class PasswordField
 *  @brief TextField with masked input.
 *  @details The mask character can be changed. Default is '*'.
 */
class PasswordField : public TextField {
public:

    PasswordField() : Item("PasswordField"), TextField(), mask('*'), isPasswordVisible(false) {promptText = "Password"; ClearText();}

    /**
     *  @brief Sets the character shown in place of each hidden character.
     *  @details Adds it to the font's charset if the font has no glyph for it.
     *           Non-ASCII masks need a char32_t literal: U'•', not '•' - the latter
     *           is a multi-character literal and compiles to garbage.
     *  @param character codepoint to mask with
     */
    void SetMask(char32_t character);
    /**
     *  @brief Sets the mask from a UTF-8 string.
     *  @param character exactly one character, e.g. "•"
     *  @throws std::invalid_argument if character is empty or longer than one character
     */
    void SetMask(const std::string& character);
    /**
     *  @brief Returns the mask character.
     *  @returns the mask's codepoint
     */
    char32_t GetMask() const;

    void MakePasswordVisible();
    void MakePasswordHidden();
    void SetPasswordVisibility(bool visible);
    void SwitchPasswordVisibility();
    bool IsPasswordVisible() const;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

private:
    char32_t mask; ///< a character displayed instead of the characters of the text
    bool isPasswordVisible;

    std::string ShownFromTo(size_t from, size_t to) const override;
};

/**
 *  @class NumericField
 *  @brief Text field for entering numbers.
 *  @details Holds a numeric value with optional bounds. The text is read when the field
 *           loses focus, the submit key included: clamped to the enabled bounds, then shown
 *           again with numberFormat. Unreadable text goes back to the previous value.
 *           Empty text stays empty and shows the prompt, the value doesn't change.
 */
class NumericField : public TextField, public virtual NumericBounds {
public:

    /**
     *  @brief Starts at 0, shown as text.
     */
    NumericField() : Item("NumericField") { SetValue(value); SetPromptText("Number goes here..."); }

    Callback onInvalidInput{"onInvalidInput"}; ///< Launches when the field loses focus with text that isn't a number

    /**
     *  @brief Handles text input.
     *  @details As in TextField, but keystrokes don't call onChange - the value
     *           only changes when the text is read.
     *  @see TextField::DoFocusAction
     */
    void DoFocusAction(float dt) override;

    /**
     *  @brief Reads the text into the value.
     *  @details Calls onChange if the value changed, onInvalidInput if the text isn't a number.
     *           Does nothing with empty text.
     */
    void Defocus() override;

    /**
     *  @brief Sets the value and shows it as text.
     *  @details Clamps to the enabled bounds, then rounds to numberFormat's precision, so the
     *           value is always what the field shows. Calls onChange only if the value changed.
     *  @param value new value
     *  @throws std::invalid_argument if the value is NaN or infinite
     */
    void SetValue(float value) override;
    /**
     *  @brief Sets the value from text.
     *  @details The text is read and shown again with numberFormat, so "05" becomes "5".
     *  @param text new text, a number
     *           Empty text isn't a number either - use ClearText to show the prompt.
     *  @note Prints a warning if the text isn't a number, and keeps the previous value.
     */
    void SetText(const std::string& text) override;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

protected:
    /**
     *  @see Item::GetCallbacks
     *  @details Adds onInvalidInput.
     */
    void GetCallbacks(std::vector<Callback*>& out) override;
};

/**
 *  @class EmbeddedNumericField
 *  @brief NumericField used as a part of composite widgets.
 *  @details numberFormat, the bounds and the value setters are hidden - the composite keeps them in step with its own.
 *  @see Embedded
 */
class EmbeddedNumericField : public NumericField, public virtual Embedded {
public:
    friend class EditableSpinner;

    void DoFocusAction(float dt) override;

protected:
    EmbeddedNumericField() : Item("EmbeddedNumericField"), Embedded(), NumericField() { DoNotExpandToTextAutomatically(); }

    using NumericField::numberFormat;
    using NumericField::SetValue;
    using NumericField::SetValueSafe;
    using NumericField::SetValueFromString;
    using NumericField::SetText;
    using NumericField::SetUpperBound;
    using NumericField::SetLowerBound;
    using NumericField::EnableUpperBound;
    using NumericField::DisableUpperBound;
    using NumericField::SetUpperBoundEnabled;
    using NumericField::EnableLowerBound;
    using NumericField::DisableLowerBound;
    using NumericField::SetLowerBoundEnabled;
    using NumericField::Clamp;
};

/**
 * @class Button
 * @brief A single click pushable item.
 * @details Shows pressedColour for a moment after a click. Has border.
 */
class Button : public TextItem {
public:
    Colour pressedColour; ///< colour shown right after a click

    Button() : Item("Button"), TextItem("Button"), pressedColour(GRAY) {}
    explicit Button(const std::string& id) : Item("Button"), TextItem(id), pressedColour(GRAY) {}

    void DrawMyself() const override;
    void DoFocusAction(float dt) override;

    void Defocus() override;

    /**
     *  @brief Sets how long pressedColour is shown after a click.
     *  @param time in seconds, default 0.1
     *  @throws std::invalid_argument if time is negative, NaN or infinite
     */
    void SetPressedTime(float time);
    float GetPressedTime() const;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

protected:
    float pressedTime = 0.1f; ///< in seconds
};

/**
 *  @class EmbeddedButton
 *  @brief Button used as a part of composite widgets.
 *  @see Embedded
 */
class EmbeddedButton : public Button, public virtual Embedded {
public:
    friend class Spinner;

    void DoFocusAction(float dt) override;

protected:
    EmbeddedButton() : Item("EmbeddedButton"), Embedded(), Button() {}
};

/**
 *  @class CheckBox
 *  @brief A turn on - turn off button.
 *  @details Width and height are the box's. Alignment sets which side of the box the label is on. Default alignment is RIGHT.
 *  With the label left or right, total width is width + label width + labelMargin + 2 * textMargin, plus borders.
 *  With the label above or below, total height is height + label height + labelMargin + 2 * textMargin, plus borders.
 *  With the label left or right, total height is either widget's height or the text's height (taken from Font), whatever is greater.
 *  border goes around the box and the label, clickBorder around the box only. If text is empty, they both cover the same area. clickBorder is drawn on the top.
 *  The mark is drawn in colour, and pressedColour fills the box while pressed.
 *  RADIO is the exception: colour fills the circle and pressedColour is the dot.
 *  All alignments are merged into one of four cardinal directions: RIGHT, LEFT, ABOVE/TOP and BOTTOM.
 *  Merging goes by horizontal axis first, so TOP_LEFT becomes LEFT. CENTRE is a degenerate case and is treated as RIGHT alignment.
 *  @see PersistentState for onChange callback handling.
 *  @note Probably works best for equal width and height, but X and TICK should work correctly nonetheless at least.
 */
class CheckBox : public TextItem, public virtual PersistentState {
public:
    Border clickBorder; ///< border solely around clickable area.
    enum Shapes {
        X,
        TICK,
        O,
        RADIO,
        // aliases
        CROSS = X,
        CHECK = TICK,
        CIRCLE = O,
        MARU = O,
        GONGPYO = O
    }; ///< mark shown while pressed
    Alignment alignment; ///< which side of the box the label is on

    CheckBox() : Item("CheckBox", 50.0f, 50.0f), PersistentState("CheckBox", 50.0f, 50.0f), TextItem("CheckBox", 50.0f, 50.0f), alignment(Alignment::RIGHT), labelMargin(10.0f), shape(CheckBox::X) {
                    font.SetFontSize(height / 2.0f);
                    DoNotTruncate(); // perhaps a max width to which might truncate label?
                    DoNotExpandToTextAutomatically();
                }

    void DrawMyself() const override;
    void DoFocusAction(float dt) override;

    /**
     *  @brief Gets total width.
     *  @details Counts the label.
     *  @see Item::GetTotalWidth
     */
    float GetTotalWidth() const override;
    /**
     *  @brief Gets total height.
     *  @details Counts the label.
     *  @see Item::GetTotalHeight
     */
    float GetTotalHeight() const override;

    /**
     *  @brief Sets the distance between the text and the box.
     *  @param value new value to be set to
     *  @throws std::invalid_argument if the new value is negative.
     */
    void SetLabelMargin(float value);
    float GetLabelMargin() const;

    /**
     *  @brief Sets new shape
     *  @param shape a shape from the Shapes enum in CheckBox
     *  @throws std::invalid_argument if the parameter is outside the available list
     */
    virtual void SetShape(const CheckBox::Shapes& shape);
    /**
     *  @brief Sets new shape
     *  @param shape a string containing the name of the shape
     *  @throws std::invalid_argument if the parameter is outside the available list
     */
    virtual void SetShape(const std::string& shape);
    Shapes GetShape() const;
    std::string GetShapeString() const;

    /** @details No-op - the label sits outside the box, so the box never grows to fit it. */
    void ExpandToText() override {}
    /** @details No-op - the label sits outside the box, so the box never resizes to fit it. */
    void FitToText() override {}
    using TextItem::Truncate;   // otherwise the override hides the other Truncate overloads
    /** @details Never cuts - the label sits outside the box, so there's no width to cut to. */
    std::string Truncate(const std::string& text, const CPPFX::Font& /*font*/, float /*maxWidth*/) const override { return text; }

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

protected:
    float labelMargin; ///< distance between the box and the label
    Shapes shape;

    struct Layout {
        ::Rectangle frame;              ///< what border goes around: box, label and margins
        ::Rectangle label;              ///< where the label is drawn
        Alignment::Alignments position; ///< side the label ended up on
    };
    Layout CalculateLayout() const; ///< layout maths shared by drawing and the totals

    Shapes StringToShape(const std::string& shape) const;
    std::string ShapeToString(const CheckBox::Shapes& shape) const;
};

/**
 *  @class RadioButton
 *  @brief Checkbox with default RADIO shape.
 *  @details Small convenience wrapper. For mutual exclusiveness, see RadioGroup.
 *  @see CheckBox
 */
class RadioButton : public CheckBox  {
public:

    RadioButton() : Item("CheckBox", 50.0f, 50.0f) {shape = RADIO;}
};

/**
 *  @class RadioGroup
 *  @brief Mutually exclusive group of RadioButtons
 */
class RadioGroup : public virtual Item, public virtual Padded {
public:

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
    std::unordered_map<std::string, std::unique_ptr<RadioButton>> buttons; ///< radio buttons
    std::vector<RadioButton*> buttonsInDrawingOrder;

    bool vertical; ///< whether the buttons will be arranged vertically or horizontally
    float buttonMargin; ///< distance from border to buttons (both x and y)
    size_t groups; ///< into how many groups will the buttons be divided (columns/rows)

    bool needsOrdering; ///< lazy ordering

    void UnpressButtons(); ///< unpresses all buttons in the group
};

/**
 *  @class DropDown
 *  @brief A choice menu dropping down after a click.
 *  @details Template over the type of the stored values. Has border.
 *  @note You probably want to give it top priority, so the unrolled list draws over other items.
 */
template <typename T>
class DropDown : public TextItem {
public:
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

    struct Header : public NestedProperty {
        public:
        friend DropDown;

        OverrideColour colour;
        Colour dividerColour;
        Border border;
        OverrideFont font;
        Colour hoveredColour;

        /**
         *  @brief Sets the thickness of the divider between the header and the list.
         *  @details Drawn in dividerColour, full width. 0 turns it off.
         *  @throws std::invalid_argument if thickness is negative
         */
        void SetDividerThickness(float thickness) {
            if (thickness < 0.0f) CPPFX_THROW_NO_ITEM(std::invalid_argument, owner->GetFxID(), owner->GetID(), "Cannot set header divider thickness: cannot be negative.");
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

        private:
            explicit Header(Item* o) : NestedProperty(o), headerDividerThickness(10.0f) { dividerColour.SetColour(BLACK); hoveredColour.BlendTo(GREY, 0.25f); }
            float headerDividerThickness;
            float hoverBlendFactor = 0.5f;
    } header{this};

    struct MenuList : public NestedProperty {
        public:
        friend DropDown;

        OverrideColour colour;
        Border border;
        OverrideFont font;
        Colour dividerColour;
        Colour hoveredColour;

        /**
         *  @brief Sets the thickness of the dividers between list items.
         *  @details Only between items - none after the last one.
         *  @throws std::invalid_argument if thickness is negative
         */
        void SetDividerThickness(float thickness) {
            if (thickness < 0.0f) CPPFX_THROW_NO_ITEM(std::invalid_argument, owner->GetFxID(), owner->GetID(), "Cannot set list divider thickness: cannot be negative.");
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
            if (height < 0.0f) CPPFX_THROW_NO_ITEM(std::invalid_argument, owner->GetFxID(), owner->GetID(), "Cannot set the height of the item in the list");
            if (font.IsOverridden() && height < font.GetFontSize()) CPPFX_WARN("Height of the item in the " + owner->GetFxID() + "'s " + owner->GetID() + " is smaller than the font's size.");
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

        private:
            explicit MenuList(Item* o) : NestedProperty(o), dividerThickness(5.0f) { dividerColour.SetColour(BLACK); hoveredColour.BlendTo(GREY, 0.25f);}
            float dividerThickness; ///< seam between rows; none after the last one
            float listItemHeight = 50.0f;   ///< row height, independent of the header's
            float hoverBlendFactor = 0.5f; ///< used for hover on labels. hoveredColour is treated as base for blend.
    } list{this};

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
        DrawRectangle(xAnchor, yAnchor, width, height, c.GetColour());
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

        DrawRectangle(xAnchor, yCurrent, width, header.GetDividerThickness(), header.dividerColour.GetColour());
        yCurrent += header.GetDividerThickness();

        for (size_t i = 0; i < valuesInOrder.size(); ++i) {
            const std::string& label = valuesInOrder[i];
            Color rowColour = labelToColour.contains(label)
                                  ? labelToColour.at(label).GetColour()
                                  : drawColour;
            if ((int)i == hoveredRow) {
                rowColour = Colour::Blend(rowColour, list.hoveredColour.GetColour(), list.GetHoverBlendFactor());
            }

            DrawRectangle(xAnchor, yCurrent, width, list.GetItemInListHeight(), rowColour);
            DrawAlignedText(Alignment::CENTRE, label, drawFont,
                            xAnchor + textMargin, yCurrent + textMargin,
                            width - (2.0f * textMargin),
                            list.GetItemInListHeight() - (2.0f * textMargin));

            if (i + 1 < valuesInOrder.size()) {
                DrawRectangle(xAnchor, yCurrent + list.GetItemInListHeight(), width,
                              list.GetDividerThickness(), list.dividerColour.GetColour());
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

/**
 *  @class ComboBox
 *  @brief DropDown<std::string> you can add items to.
 *  @details Type into addArea and press Enter to add a label and pick it. An added label is also its value.
 */
class ComboBox : public DropDown<std::string> {
public:
    EmbeddedTextField addArea;

    ComboBox() : Item("ComboBox"), DropDown<std::string>() {
        addArea.ClearText();
        addArea.SetPromptText("Add new item");
        addArea.Hide();
    }

    Callback onCommit{"onCommit"}; ///< Called when add area's new label is submitted

    void DrawMyself() const override;
    void DoFocusAction(float dt) override;
    void DoFocusAction(float dt, Vector2 mousePosition) override;

    /** @see DropDown::SetX @details Moves addArea. */
    void SetX(float x) override;
    /** @see DropDown::SetY @details Moves addArea. */
    void SetY(float y) override;
    /** @see DropDown::SetWidth @details Resizes addArea. */
    void SetWidth(float value) override;
    /** @see DropDown::SetHeight @details Resizes addArea. */
    void SetHeight(float value) override;

    void SetToWorld() override;
    void SetToScreen() override;

    void MakeVisible() override;
    void MakeInvisible() override;
    void SetVisible(bool flag) override;

    void MakeActive() override;
    void MakeInactive() override;
    void SetInactive(bool flag) override;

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
     *  @brief Checks whether addArea takes focus as the dropdown unrolls.
     *  @returns true if addArea focuses on open
     */
    bool DoesAddAreaFocusOnSecondClick() const;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

private:
    void CommitAddArea();

    void GetCallbacks(std::vector<Callback*>& out) override;

    bool opensOnSecondClick = true; ///< if true, the click that unrolls the dropdown doesn't reach addArea
};

/**
 *  @class SearchableDropDown
 *  @brief DropDown<std::string> with a search field.
 *  @details Typing into searchArea filters the list. By default a label stays if it starts with the typed text.
 */
class SearchableDropDown : public DropDown<std::string> {
public:
    EmbeddedTextField searchArea;

    SearchableDropDown() : Item("SearchableDropDown"), DropDown<std::string>() {
        searchArea.ClearText();
        searchArea.SetPromptText("Search");
        searchArea.Hide();
    }

    void DrawMyself() const override;
    void DoFocusAction(float dt) override;
    void DoFocusAction(float dt, Vector2 mousePosition) override;

    /** @see DropDown::SetX @details Moves searchArea. */
    void SetX(float x) override;
    /** @see DropDown::SetY @details Moves searchArea. */
    void SetY(float y) override;
    /** @see DropDown::SetWidth @details Resizes searchArea. */
    void SetWidth(float value) override;
    /** @see DropDown::SetHeight @details Resizes searchArea. */
    void SetHeight(float value) override;

    void SetToWorld() override;
    void SetToScreen() override;

    void MakeVisible() override;
    void MakeInvisible() override;
    void SetVisible(bool flag) override;

    void MakeActive() override;
    void MakeInactive() override;
    void SetInactive(bool flag) override;

    /**
     *  @see Item::Focus
     *  @details Unrolls the dropdown and reveals searchArea. Arms the click-swallowing flag,
     *  unless the SearchableDropDown is set to focus searchArea immediately.
     */
    void Focus() override;
    /** @see Item::Defocus @details Clears and defocuses searchArea. */
    void Defocus() override;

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
     *  @brief Checks whether searchArea takes focus as the dropdown unrolls.
     *  @returns true if searchArea focuses on open
     */
    bool DoesSearchAreaFocusOnSecondClick() const;

    float GetListContentHeight() const override; ///< height of the filtered list.
    /**
     *  @brief Height of N items inside the list border.
     *  @details Header divider, rows, and the dividers between them. An empty
     *           dropdown still measures the header divider, so opening one
     *           shows a stub.
     *  @param number number of items in the list
     */
    float GetListContentHeight(size_t number) const;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

private:
     bool opensOnSecondClick = true; ///< if true, the click that unrolls the dropdown doesn't reach searchArea
     /**
      * @brief Decides whether the label (first argument) belongs in the list based on the value of TextField (second argument).
      * @see DefaultSearch
      */
     std::function<bool(const std::string&, const std::string&)> customSearch;
     std::vector<size_t> filtered;   ///< indices into valuesInOrder
     std::string lastQuery;
     bool filterDirty = true;        ///< set this wherever valuesInOrder changes

     void DrawList() const override;
     void DrawFrame() const override;
     void FilterList();
     bool DefaultSearch(const std::string& label, const std::string& query) const; ///< simple filter, checks whether the label begins with the text in searchArea
};

// --- Containers ---

/**
 *  @class Workspace
 *  @brief A simple container that keeps items in bounds.
 *  @details If item is outside the workspace, it gets pushed back to the nearest side inside the area.
 */
class Workspace : public Container {
public:

    Workspace() : Item("Workspace"), Container("Workspace", 500.0f, 500.0f) {}

    void SetPositionsOfItems() override;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();
};

/**
 *  @class AnchorPane
 *  @brief A container keeping its children in the same relative positions to it after moving and changing dimensions.
 */
class AnchorPane : public Container {
public:

    AnchorPane() : Item("AnchorPane", 500.0f, 500.0f), Container("AnchorPane", 500.0f, 500.0f), previousX(0.0f), previousY(0.0f), previousWidth(500.0f), previousHeight(500.0f) {}

    void SetPositionsOfItems() override;

    /**
     *  @see Item::SetX
     *  @details Saves previous x
     */
    void SetX(float x) override;
    /**
     *  @see Item::SetY
     *  @details Saves previous y
     */
    void SetY(float y) override;
    /**
     *  @see Item::SetWidth
     *  @details Saves previous width
     */
    void SetWidth(float value) override;
    /**
     *  @see Item::SetHeight
     *  @details Saves previous height
     */
    void SetHeight(float value) override;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

private:
    // used for recalculating positions of children when pane moves or reshapes.
    float previousX;
    float previousY;
    float previousWidth;
    float previousHeight;
};

/**
 *  @class VBox
 *  @brief A container for displaying the items in a vertical column.
 *  @details Height automatically increases with items.
 */
class VBox : public Box {
public:

    VBox() : Item("VBox"), Box("VBox", 100.0f, 200.0f) {}

    void SetPositionsOfItems() override;
    /**
     *  @see Item::GetTotalHeight
     *  @details Height, or the children's total height if that's greater.
     */
    float GetTotalHeight() const override;

    float GetChildrenTotalLength() const override;
    float GetItemsTotalHeight() const; ///< same as GetChildrenTotalLength

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();
};

/**
 *  @class HBox
 *  @brief A container for displaying the items in a horizontal line.
 *  @details Width automatically increases with items.
 */
class HBox : public Box {
public:

    HBox() : Item("HBox"), Box("HBox", 200.0f, 100.0f) {}

    void SetPositionsOfItems() override;
    /**
     *  @see Item::GetTotalWidth
     *  @details Width, or the children's total width if that's greater.
     */
    float GetTotalWidth() const override;

    float GetChildrenTotalLength() const override;
    float GetItemsTotalWidth() const; ///< same as GetChildrenTotalLength

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();
};

/**
 *  @class Spinner
 *  @brief A value picker. Use buttons to increase or decrease value.
 *  @details Can wrap around. Composed of buttons. Has border. Has font. Bounds come from NumericBounds and are inclusive.
 *           Steps land on a grid counted from the lower bound if it's enabled, otherwise from 0 - with step 5 and
 *           no lower bound, 7 goes up to 10 and down to 5. The value is shown with numberFormat.
 *           Width includes the buttons.
 */
class Spinner : virtual public Item, public virtual NumericBounds {
public:
    EmbeddedButton incrementButton; ///< its onClick calls Increment by default, can be replaced
    EmbeddedButton decrementButton; ///< its onClick calls Decrement by default, can be replaced

    Font font;
    Border showBorder; ///< border around the shown value

    Spinner()
        : Item("Spinner", 200.0f, 100.0f), font(height / 2.0f), valueMargin(10.0f), stepValue(1.0f), allowWrap(false) {
            Initialise();
    }
    explicit Spinner(const std::string& /*fxID*/)
        : Item("Spinner", 200.0f, 100.0f), font(height / 2.0f), valueMargin(10.0f), stepValue(1.0f), allowWrap(false) {
            Initialise();
    }

    void DrawMyself() const override;
    void DoFocusAction(float dt) override;
    /**
     *  @brief Checks whether the buttons were clicked and calls their callback.
     */
    void DoFocusAction(float dt, Vector2 mousePosition) override;
    void DoHoverAction(float dt, const Vector2 mousePosition) override;
    void Dehover() override;
    /**
     *  @see Item::WasIClicked
     *  @details Reaches the buttons' right edge, past width by showBorder's thickness.
     */
    bool WasIClicked(Vector2 mousePosition) const override;

    void GetCallbacks(std::vector<Callback*>& out) override;

    void SetToScreen() override;
    void SetToWorld() override;

    /**
     *  @brief Sets the current value.
     *  @details Clamps to the enabled bounds, then rounds to numberFormat's precision, so the
     *           value is always what's shown. Calls onChange only if the value changed.
     *  @param value new value
     *  @throws std::invalid_argument if the value is NaN or infinite
     */
    void SetValue(float value) override;
    /**
     *  @brief Sets by how much will the value be incremented/decremented after a button press.
     *  @param step new step, positive
     *  @throws std::invalid_argument if the step isn't positive, or is NaN or infinite
     *  @note Prints a warning if the step has more decimals than numberFormat's precision - the value
     *        is rounded after every step, so it would get stuck or skip.
     *  @note Prints a warning if the step is bigger than the range between the enabled bounds.
     */
    void SetStep(float step);
    float GetStep() const;
    /**
     *  @brief Makes the value wrap around between the bounds.
     *  @details Going past the upper bound gives the lower one and the other way round. Needs both bounds enabled.
     */
    void AllowWrap();
    void StopWrapping();
    void SetWrap(const bool flag);
    bool IsWrapAllowed() const;

    /**
     *  @brief Sets the distance between limits and the value display.
     *  @param margin the new value
     *  @throws std::invalid_argument if the margin is negative
     */
    virtual void SetValueMargin(float margin);
    virtual float GetValueMargin() const;

    /**
     *  @see Item::SetX
     *  @details Moves the buttons too.
     */
    void SetX(float x) override;
    /**
     *  @see Item::SetY
     *  @details Moves the buttons too.
     */
    void SetY(float y) override;
    /**
     *  @see Item::SetWidth
     *  @details Width includes the buttons, so the shown value gets what's left. Moves the buttons to the new right edge.
     */
    void SetWidth(float value) override;
    /**
     *  @see Item::SetHeight
     *  @details Updates buttons height - each gets half.
     */
    void SetHeight(float value) override;

    /**
     *  @brief Sets the width of the buttons.
     *  @details Keeps the total width - the shown value gets the difference.
     *  @param value new width of the buttons
     *  @throws std::invalid_argument if value is negative.
     */
    void SetButtonsWidth(float value);

    /**
     *  @see Item::GetTotalWidth
     *  @details width, plus showBorder and border on both sides
     */
    float GetTotalWidth() const override;
    /**
     *  @see Item::GetTotalHeight
     *  @details height, plus showBorder and border on both sides
     */
    float GetTotalHeight() const override;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

protected:
    float valueMargin; ///< distance between value and border

    float stepValue; ///< single press increase/decrease
    bool allowWrap; ///< causes overflow and underflow of values: max + step = min, min - step = max.

    void Initialise(); ///< Sets up buttons
    void Increment(); ///< Goes one step up the grid
    void Decrement(); ///< Goes one step down the grid
};

/**
 *  @class EditableSpinner
 *  @brief Spinner in which you can enter a value.
 *  @details Composed of a Spinner and a NumericField. The text is read when the field loses focus or is
 *           submitted, and before a button press, so typing 5 and pressing up gives 6. Text that isn't
 *           a number keeps the previous value and arms editArea.onInvalidInput.
 *           editArea keeps the spinner's value, bounds, numberFormat, showBorder, colour, font and value margin - set them on the spinner.
 */
class EditableSpinner : virtual public Item, public Spinner {
public:
    EmbeddedNumericField editArea;

    EditableSpinner() : Item("EditableSpinner"), Spinner("EditableSpinner") {
        editArea.SetX(xAnchor);
        editArea.SetY(yAnchor);
        editArea.SetWidth(width - incrementButton.GetWidth());
        editArea.SetHeight(height);
        editArea.border.SetThickness(2.0f);
        editArea.font.SetFontSize(font.GetFontSize());
        SyncEditArea();
        editArea.SetValue(value);
    }

    /**
     *  @see Item::GetCallbacks
     *  @details Adds editArea's callbacks, onInvalidInput included.
     */
    void GetCallbacks(std::vector<Callback*>& out) override;

    void DrawMyself() const override;
    /**
     *  @brief Copies the spinner's settings into editArea.
     *  @details When numberFormat has changed, the value is set again, so it's rounded to the new precision. Not while typing.
     *  @see SyncEditArea
     */
    void DoPassiveAction(float dt) override;
    void DoFocusAction(float dt) override;
    void DoFocusAction(float dt, Vector2 mousePosition) override;
    /**
     *  @brief Defocuses and reads the text, if it was being edited.
     */
    void Defocus() override;

    void SetToScreen() override;
    void SetToWorld() override;

    /**
     *  @see Spinner::SetX
     *  @details Moves editArea.
     */
    void SetX(float x) override;
    /**
     *  @see Spinner::SetY
     *  @details Moves editArea.
     */
    void SetY(float y) override;
    /**
     *  @see Spinner::SetWidth
     *  @details Changes the width of the text field.
     */
    void SetWidth(float value) override;
    /**
     *  @see Spinner::SetHeight
     *  @details Changes the height of the text field.
     */
    void SetHeight(float value) override;
    /**
     *  @see Spinner::SetValue
     *  @details Puts the value into the text field.
     */
    void SetValue(float value) override;

    /**
     *  @see Spinner::SetValueMargin
     *  @details Sets editArea's text margin.
     */
    void SetValueMargin(float margin) override;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

private:
    void SyncEditArea(); ///< copies bounds, numberFormat, showBorder, colour, font and value margin into editArea, without warnings. Not the value - SetValue does that
    void CommitEditArea(); ///< if editArea is being edited, defocuses it and takes its value
};

/**
 *  @class ProgressIndicator
 *  @brief Round progress indicator.
 *  @details DOTS and ARC are spinners, CIRCLE fills like a pie, RING like a ring.
 *           While indefinite, spinners are drawn as they are and the others are replaced by indefiniteShape.
 *           Width is the diameter. Each shape's own settings are in dots, arc and ring. For a bar, use ProgressBar.
 */
class ProgressIndicator : public ProgressItem, public virtual Circular {
public:
    enum Shapes {DOTS, ARC, CIRCLE, RING};

    Colour trackColour; ///< unfilled part of CIRCLE and RING, and behind ARC. BLANK by default

    /**
     *  @brief Settings of DOTS.
     */
    struct Dots : public NestedProperty {
        friend ProgressIndicator;

        /**
         *  @param count number of dots, default 8
         *  @throws std::invalid_argument if count is less than 1
         */
        void SetCount(int count);
        int GetCount() const;
        /**
         *  @param fraction radius of a dot as a fraction of the indicator's radius, default 1/6
         *  @throws std::invalid_argument if fraction is outside (0, 1)
         */
        void SetSize(float fraction);
        float GetSize() const;
        /**
         *  @brief Sets how many dots fade behind the leading one.
         *  @details Dots past the trail are drawn at the minimum alpha. Default is all of them.
         *  @throws std::invalid_argument if length is negative
         */
        void SetTrailLength(int length);
        int GetTrailLength() const;
        /**
         *  @param alpha the faintest a dot gets, default 0.15
         *  @throws std::invalid_argument if alpha is outside 0 - 1
         */
        void SetMinimumAlpha(float alpha);
        float GetMinimumAlpha() const;
        /**
         *  @param seconds how long one revolution takes, default 1
         *  @throws std::invalid_argument if seconds is not positive
         */
        void SetRevolutionDuration(float seconds);
        float GetRevolutionDuration() const;

    private:
        explicit Dots(Item* o) : NestedProperty(o), count(8), size(1.0f / 6.0f), trailLength(std::numeric_limits<int>::max()),
                                 minimumAlpha(0.15f), revolutionDuration(1.0f) {}
        int count;
        float size; ///< fraction of the radius
        int trailLength;
        float minimumAlpha;
        float revolutionDuration; ///< in seconds
    } dots{this};

    /**
     *  @brief Settings of ARC.
     */
    struct Arc : public NestedProperty {
        friend ProgressIndicator;

        /**
         *  @param degrees default 90
         *  @throws std::invalid_argument if degrees is outside (0, 360)
         */
        void SetLength(float degrees);
        float GetLength() const;
        /**
         *  @param fraction of the radius, default 0.2. 1 makes it a wedge.
         *  @throws std::invalid_argument if fraction is outside (0, 1]
         */
        void SetThickness(float fraction);
        float GetThickness() const;
        /**
         *  @param seconds how long one revolution takes, default 1
         *  @throws std::invalid_argument if seconds is not positive
         */
        void SetRevolutionDuration(float seconds);
        float GetRevolutionDuration() const;

    private:
        explicit Arc(Item* o) : NestedProperty(o), length(90.0f), thickness(0.2f), revolutionDuration(1.0f) {}
        float length; ///< in degrees
        float thickness; ///< fraction of the radius
        float revolutionDuration; ///< in seconds
    } arc{this};

    /**
     *  @brief Settings of RING.
     */
    struct Ring : public NestedProperty {
        friend ProgressIndicator;

        /**
         *  @param fraction of the radius, default 0.2. 1 makes it a CIRCLE.
         *  @throws std::invalid_argument if fraction is outside (0, 1]
         */
        void SetThickness(float fraction);
        float GetThickness() const;

    private:
        explicit Ring(Item* o) : NestedProperty(o), thickness(0.2f) {}
        float thickness; ///< fraction of the radius
    } ring{this};

    ProgressIndicator() : Item("ProgressIndicator", 100.0f, 100.0f), Circular(), ProgressItem("ProgressIndicator"),
                          trackColour(BLANK), shape(DOTS), indefiniteShape(DOTS), clockwise(true), startAngle(-90.0f) {}

    /**
     *  @param shape DOTS, ARC, CIRCLE or RING
     *  @throws std::invalid_argument if shape is outside the enum
     */
    void SetShape(Shapes shape);
    /**
     *  @param shape name of the shape, e.g. "RING"
     *  @throws std::invalid_argument if the name is unknown
     */
    void SetShape(const std::string& shape);
    Shapes GetShape() const;
    std::string GetShapeString() const;

    /**
     *  @brief Sets the shape drawn while indefinite, if the main shape can't be drawn without a value.
     *  @param shape DOTS or ARC
     *  @throws std::invalid_argument for shapes that need a value
     */
    void SetIndefiniteShape(Shapes shape);
    /**
     *  @param shape name of the shape, e.g. "DOTS"
     *  @throws std::invalid_argument if the name is unknown or the shape needs a value
     */
    void SetIndefiniteShape(const std::string& shape);
    Shapes GetIndefiniteShape() const;
    std::string GetIndefiniteShapeString() const;

    /** @brief Fills and spins clockwise. Default. */
    void MakeClockwise();
    void MakeCounterclockwise();
    void SetClockwise(bool flag);
    bool IsClockwise() const;

    /**
     *  @brief Sets where CIRCLE and RING start filling, and where the spinners start.
     *  @param degrees 0 is 3 o'clock, -90 is 12 o'clock. Default -90.
     */
    void SetStartAngle(float degrees);
    float GetStartAngle() const;

    void DoPassiveAction(float dt) override; ///< advances the animation

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

protected:
    Shapes shape;
    Shapes indefiniteShape; ///< drawn while indefinite if shape can't be
    bool clockwise;
    float startAngle; ///< in degrees

    void DrawProgress() const override;
    void DrawValue() const override; ///< centred on the circle
    void DrawBorder() const override; ///< around the circle
    void DrawDots() const;
    void DrawArc() const;
    void DrawCircleFill() const;
    void DrawRingFill() const;
    Shapes GetDrawnShape() const; ///< shape, or indefiniteShape if shape can't be drawn while indefinite
    float GetSpinAngle(float revolutionDuration) const; ///< current rotation of a spinner, in degrees
    void DrawFill(float innerRadius) const; ///< draws CIRCLE and RING; an inner radius of 0 draws a pie

    static bool IsIndefiniteCapable(Shapes shape);
    Shapes StringToShape(const std::string& shape) const;
    std::string ShapeToString(Shapes shape) const;
};

/**
 *  @class ProgressBar
 *  @brief Horizontal progress bar.
 *  @details FILL fills up, SWEEP is a chunk moving across. Either can be solid or segmented.
 *           While indefinite, FILL is replaced by SWEEP. Sweep's own settings are in sweep.
 */
class ProgressBar : public ProgressItem {
public:
    enum Shapes {FILL, SWEEP};

    Colour barColour; ///< colour of the filled part and the sweep

    /**
     *  @brief Settings of SWEEP.
     */
    struct Sweep : public NestedProperty {
        friend ProgressBar;

        enum Motions {WRAP, BOUNCE}; ///< how the sweep moves

        /**
         *  @brief Sets the length of the sweeping chunk.
         *  @details On a segmented bar, rounded to whole segments, at least one.
         *  @param fraction of the inner width, default 0.25
         *  @throws std::invalid_argument if fraction is outside (0, 1]
         */
        void SetLength(float fraction);
        float GetLength() const;
        /**
         *  @param seconds how long one pass takes, default 1.5
         *  @throws std::invalid_argument if seconds is not positive
         */
        void SetPassDuration(float seconds);
        float GetPassDuration() const;
        /**
         *  @param motion WRAP or BOUNCE, default WRAP
         *  @throws std::invalid_argument if motion is outside the enum
         */
        void SetMotion(Motions motion);
        /**
         *  @param motion name of the motion, e.g. "BOUNCE"
         *  @throws std::invalid_argument if the name is unknown
         */
        void SetMotion(const std::string& motion);
        Motions GetMotion() const;
        std::string GetMotionString() const;

    private:
        explicit Sweep(Item* o) : NestedProperty(o), length(0.25f), passDuration(1.5f), motion(WRAP) {}
        float length; ///< fraction of the inner width
        float passDuration; ///< in seconds
        Motions motion;

        Motions StringToMotion(const std::string& motion) const;
        std::string MotionToString(Motions motion) const;
    } sweep{this};

    ProgressBar() : Item("ProgressBar"), ProgressItem("ProgressBar"),
                    barColour(GREEN), shape(FILL), barMargin(5.0f), segmented(false), numberOfSegments(10), gapBetweenSegments(1.0f) {}

    /**
     *  @param shape FILL or SWEEP
     *  @throws std::invalid_argument if shape is outside the enum
     */
    void SetShape(Shapes shape);
    /**
     *  @param shape name of the shape, e.g. "SWEEP"
     *  @throws std::invalid_argument if the name is unknown
     */
    void SetShape(const std::string& shape);
    Shapes GetShape() const;
    std::string GetShapeString() const;

    /**
     *  @param value distance between the edge of the bar and the filled part
     *  @throws std::invalid_argument if value is negative
     *  @note Prints a warning if it doesn't fit the bar. It's kept, and drawn clamped while it doesn't fit.
     */
    void SetBarMargin(float value);
    float GetBarMargin() const;
    /**
     *  @throws std::invalid_argument if value is less than 1
     *  @note Prints a warning if the gap no longer fits.
     */
    void SetNumberOfSegments(int value);
    int GetNumberOfSegments() const;
    /**
     *  @throws std::invalid_argument if value is negative
     *  @note Prints a warning if it doesn't fit the bar. It's kept, and drawn clamped while it doesn't fit.
     */
    void SetGapBetweenSegments(float value);
    float GetGapBetweenSegments() const;
    /**
     *  @brief Sets the number of segments and the gap between them.
     *  @throws std::invalid_argument if number is less than 1 or gap is negative
     *  @note Prints a warning if the gap doesn't fit. It's kept, and drawn clamped while it doesn't fit.
     */
    void SetSegments(int number, float gap);

    void Segmented();
    void Solid();
    void SetSegmented(bool flag);
    bool IsSegmented() const;

    void DoPassiveAction(float dt) override; ///< advances the animation

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

protected:
    Shapes shape;

    void DrawProgress() const override;
    void DrawSolid() const;
    void DrawSegments() const;
    void DrawSegment(int index) const; ///< draws one filled segment
    void DrawSweep() const;
    void DrawSegmentedSweep() const;

    ::Rectangle GetInnerRectangle() const; ///< the bar inside barMargin
    float GetSegmentWidth() const;
    int GetSweepSegments() const; ///< sweep length in whole segments, at least one
    float GetSweepPhase() const; ///< 0 - 1 through the current pass, motion applied

    float GetMaxBarMargin() const; ///< the largest margin that fits
    float GetEffectiveBarMargin() const; ///< the margin as drawn
    float GetMaxGap() const; ///< the largest gap that leaves every segment minimumSegmentWidth wide
    float GetEffectiveGap() const; ///< the gap as drawn

    Shapes StringToShape(const std::string& shape) const;
    std::string ShapeToString(Shapes shape) const;

private:
    float barMargin; ///< distance between the edge of the bar and the filled part
    bool segmented;
    int numberOfSegments;
    float gapBetweenSegments;

    static constexpr float minimumSegmentWidth = 1.0f; ///< in pixels
};

/**
 *  @class PressedButton
 *  @brief Button that stays pressed until clicked again.
 *  @details Shows pressedText and pressedColour while pressed. Has border.
 */
class PressedButton : public TextItem, public virtual PersistentState {
public:

    PressedButton() : Item("PressedButton"), TextItem("PressedButton"), pressedText("Pressed Button") {}

    void DrawMyself() const override;
    void DoFocusAction(float dt) override;
    void DoFocusAction(float dt, Vector2 mousePosition) override;

    void SetPressedText(const std::string& value);
    void ClearPressedText();
    const std::string& GetPressedText() const;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

private:
    std::string pressedText; ///< text shown while pressed
};

/**
 *  @class List
 *  @brief Shows values as text, in a column or a row.
 *  @details Strings are shown as they are, numbers through std::to_string. Anything else needs SetDisplayMethod.
 */
template<typename T>
class List : public virtual Item, public virtual Padded {
public:
    Font font;


    List() : Item("List"), Padded(), font(height / 4), vertical(true) {}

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
    std::vector<T> GetItems() const {
        return items;
    }

    void Sort() {
        std::sort(items.begin(), items.end());
    }
    void ReverseSort() {
        std::sort(items.begin(), items.end());
        std::reverse(items.begin(), items.end());

    }
    template<typename Compare>
    void SortBy(Compare sortingMethod) {
        std::sort(items.begin(), items.end(), sortingMethod);
    }

    template<typename Compare>
    void ReverseSortBy(Compare sortingMethod) {
        std::sort(items.begin(), items.end(), sortingMethod);
        std::reverse(items.begin(), items.end());
    }

    /** @brief Sets how an item is turned into text. */
    void SetDisplayMethod(const std::function<std::string(const T&)>& displayMethod) {
        this->displayMethod = displayMethod;
    }

    size_t GetSize() const {
        return items.size();
    }


    /**
     * @throws std::runtime_error if display method not set for a type that is not a string nor is able to use to_string.
     * @see Item::DrawMyself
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

    void DoFocusAction(float /*dt*/) override {
        return;
    }

    void SetVertical() {
        vertical = true;
    }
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
    bool IsVertical() const {
        return vertical;
    }

    /**
     *  @brief Returns total width.
     *  @see Item::GetTotalWidth
     *  @returns width if vertical, sum of padding and items (in string form) length otherwise.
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
     *  @returns height if not vertical, sum of padding and font size times number of items otherwise.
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

    bool vertical; ///< whether the next item in the list will be next to or under the previous one
};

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

/**
 *  @class Line
 *  @brief Straight line.
 *  @details Has two modes of drawing: by end point or by angle and length. Doesn't use border.
 */
class Line : public Shape {
public:

    Line() : Item("Line"), Shape("Line"), pointToPoint(true), thickness(10.0f), angle(0.0f), xEnd(xAnchor + width), yEnd(yAnchor) {}

    /**
     *  @brief Returns length of the line.
     *  @details Use it to smoothly go between methods of drawing, at least length wise.
     *  @returns Line's length.
     */
    float CalculateMyArea() const override;

    void DrawMyself() const override;

    //bool WasIClicked(Vector2 mousePosition) const override; // TODO FIX IT IT HAS A RECTANGULAR HIT DETECTION

    /**
     *  @brief Sets length of the line.
     *  @details Used only when drawing by length and angle.
     *  @param length new value of length
     *  @throws std::invalid_argument if the length is negative
     *  @note Uses width internally.
     */
    void SetLength(float length);
    float GetLength() const;
    /**
     *  @brief Sets the width of the line.
     *  @details In angle and length mode, sets the length directly.
     *  In point to point mode, moves the end point horizontally,
     *  setting the horizontal leg of the right triangle formed by the line.
     *  @param value new value
     *  @throws std::invalid_argument if value is negative
     *  @see SetLength
     *  @see SetEndPoint
     */
    void SetWidth(float value) override;

    /**
     *  @brief Sets the height of the line.
     *  @details In angle and length mode, sets the length directly.
     *  In point to point mode, moves the end point vertically,
     *  setting the vertical leg of the right triangle formed by the line.
     *  @param value new value
     *  @throws std::invalid_argument if value is negative
     *  @see SetLength
     *  @see SetEndPoint
     */
    void SetHeight(float value) override;

    /**
     *  @brief Returns the horizontal extent of the line.
     *  @details In point to point mode, returns the absolute horizontal distance between start and end points.
     *  In angle and length mode, returns the horizontal component of the length vector.
     *  @returns Horizontal leg of the bounding triangle.
     */
    float GetWidth() const override;

    /**
     *  @brief Returns the vertical extent of the line.
     *  @details In point to point mode, returns the absolute vertical distance between start and end points.
     *  In angle and length mode, returns the vertical component of the length vector.
     *  @returns Vertical leg of the bounding triangle.
     */
    float GetHeight() const override;

    /**
     *  @brief Returns the total height of the line's bounding box.
     *  @details GetHeight plus thickness, accounting for the physical space the line occupies.
     *  @see GetHeight
     */
    float GetTotalHeight() const override;

    /**
     *  @brief Returns the total width of the line's bounding box.
     *  @details GetWidth plus thickness, accounting for the physical space the line occupies.
     *  @see GetWidth
     */
    float GetTotalWidth() const override;

    /**
     *  @brief Sets the angle at which the line is drawn.
     *  @details Used only when drawing by length and angle.
     *  @param angle in degrees
     *  @throws std::out_of_range if the angle is beyond the 0 - 360 range.
     */
    void SetAngle(float angle);
    /**
     *  @brief Changes angle by a value.
     *  @details Change can be negative. Handles overflow and underflow.
     *  @param change how much the angle will move.
     */
    void IncreaseAngle(float change);
    float GetAngle() const;

    /**
     *  @brief Sets the end of the line.
     *  @details Used only when the drawing method is set to pointToPoint.
     *  @param x x coordinate of the end
     *  @param y y coordinate of the end
     *  @note Prints a warning if the end point is the same as the starting point.
     */
    void SetEndPoint(float x, float y);
    /**
     *  @brief Sets the end of the line.
     *  @details Used only when the drawing method is set to pointToPoint.
     *  @param coordinates the end point
     *  @note Prints a warning if the end point is the same as the starting point.
     */
    void SetEndPoint(Vector2 coordinates);
    float GetEndX() const;
    float GetEndY() const;
    Vector2 GetEndPoint() const;

    /**
     *  @brief Sets the thickness of the line.
     *  @param thickness new value of thickness.
     *  @throws std::invalid_argument if the thickness is negative.
     */
    void SetThickness(float thickness);
    float GetThickness() const;

    /**
     *  @brief Sets the drawing mode to from point to point.
     *  @details Set the end with SetEndPoint.
     */
    void DrawPointToPoint();
    /**
     *  @brief Sets the drawing mode to using length and angle.
     *  @details Set length and angle to draw it.
     */
    void DrawLengthAndAngle();
    /**
     *  @brief Sets drawing method.
     *  @param flag true - point to point, false - length and angle.
     */
    void SetDrawingMethod(bool flag);
    /**
     *  @brief Returns drawing method.
     *  @returns true - point to point, false - length and angle.
     */
    bool GetDrawingMethod() const;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

private:
    bool pointToPoint; ///< method of drawing. False is based on angle and length (width)
    float thickness; ///< thickness of the line
    float angle; ///< angle at which the line will be drawn (from X axis counterclockwise).
    float xEnd; ///< in point to point method: point at which the line should end.
    float yEnd; ///< in point to point method: point at which the line should end.

    void CalculateLength(); // sets length (width)
};

/**
 *  @class Square
 *  @brief Equal sides.
 *  @details Uses only width, height follows it.
 */
class Square : public Shape {
public:

    Square() : Item("Square"), Shape("Square") {height = width;}

    void DrawMyself() const override;

    float CalculateMyArea() const override; ///< width * width

    void SetWidth(float value) override; ///< also sets height
    void SetHeight(float value) override; ///< sets width, and height with it
    float GetHeight() const override; ///< returns width
    float GetTotalHeight() const override;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();
};

/**
 *  @class Rectangle
 *  @brief Rectangle shape.
 *  @details Clashes with raylib's Rectangle under using namespace CPPFX - write CPPFX::Rectangle.
 */
class Rectangle : public Shape {
public:

    Rectangle() : Item("Rectangle"), Shape("Rectangle") {}

    void DrawMyself() const override;

    float CalculateMyArea() const override; ///< width * height

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();
};

/**
 *  @class Circle
 *  @brief Is a perfect circle.
 *  @details Composes Circular for x,y translation and radius.
 */
class Circle : public Shape, public virtual Circular {
public:

    Circle() : Item("Circle"), Shape("Circle") {}

    void DrawMyself() const override;

    float CalculateMyArea() const override; ///< uses raylib's PI definition. PI * (width/2)^2

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();
};

// --- Sprite ---

/**
 *  @class Sprite
 *  @brief A 2D texture
 *  @details Wrapper over raylib's Texture2D. Colour is the tint over texture - defaults to WHITE for that reason.
 *  @see Texture2D
 */
class Sprite : public Item {
public:

    Sprite() : Item("Sprite"), texture{}, filePath(""),
                rotation(0.0f), scale(1.0f), xShift(0.0f), yShift(0.0f),
                textureHasBeenLoaded(false), ownsTexture(false), autoFits(true) {colour.SetColour(WHITE);}

    ~Sprite() {
        if (textureHasBeenLoaded && ownsTexture) {::UnloadTexture(texture);}
    }

    /**
     *  @brief Draws the texture.
     *  @details Wrapper over DrawTextureEx
     *  @see ::DrawTextureEx
     */
    void DrawMyself() const override;
    void DoFocusAction(float dt) override;

    /**
     *  @brief Sets the file path for later loading.
     *  @param path path to the file; file name
     *  @throws std::invalid_argument if path is empty
     */
    void SetFilePath(const std::string& path);
    const std::string& GetFilePath() const;
    void ClearFilePath();

    /**
     *  @brief Loads the texture from the stored path.
     *  @details Wrapper over raylib's LoadTexture. Assumes it's the primary source of the texture, responsible for its unloading.
     *  @see ::LoadTexture
     *  @throws std::runtime_error if the path is empty or if the texture did not load properly.
     */
    void LoadTexture();
    /**
     *  @brief Loads the texture from the parameter
     *  @details Wrapper over raylib's LoadTexture. Doesn't update the stored path. Assumes it's the primary source of the texture, responsible for its unloading.
     *  @param fileName path to the file
     *  @see ::LoadTexture
     *  @throws std::invalid_argument if fileName is empty
     *  @throws std::runtime_error if the texture did not load properly.
     */
    void LoadTexture(const std::string& fileName);
    /**
     *  @brief Unloads the texture
     *  @details Wrapper over raylib's UnloadTexture.
     *  @throws std::runtime_error if this Sprite doesn't own a texture - nothing loaded, or set with SetTexture.
     *  @see ::UnloadTexture()
     */
    void UnloadTexture();
    /**
     *  @brief Checks if the texture has loaded correctly.
     *  @details Wrapper over raylib's IsTextureValid.
     *  @returns true if is valid
     *  @see ::IsTextureValid()
     */
    bool IsTextureValid() const;

    void SetRotation(float rotation); ///< in degrees
    float GetRotation() const;

    /**
     *  @brief Sets the scale of the texture (shrinks or enlarges it).
     *  @param scale new scale
     *  @throws std::invalid_argument if scale is 0
     */
    void SetScale(float scale);
    float GetScale() const;

    /**
     *  @brief Sets the texture by another texture.
     *  @details Assumes the texture is stored elsewhere. Unload it there.
     *  @param texture new texture to be copied to this one.
     *  @throws std::invalid_argument if the new texture has not loaded properly.
     */
    void SetTexture(const Texture2D& texture);
    Texture2D GetTexture() const;
    void ClearTexture();

    /**
     *  @brief Changes dimensions to fit with those of the texture.
     *  @details Called automatically on loading or setting a texture, and on SetScale, while auto fitting is on.
     *  @throws std::runtime_error if there's no valid texture
     */
    void FitToTexture();
    /**
     *  @brief Turns automatic fitting to the texture's size on.
     *  @details Turned on by default.
     */
    void EnableAutoFitting();
    /**
     *  @brief Turns automatic fitting to the texture's size off.
     */
    void DisableAutoFitting();
    /**
     *  @brief Turns automatic fitting to the texture's size on or off.
     *  @details Turned on by default.
     *  @param value true for enabled auto fitting
     */
    void SetAutoFitting(bool value);
    /**
     *  @brief Checks whether auto fitting is on.
     *  @returns true if yes
     */
    bool IsAutoFitting() const;

    void    SetXShift(float shift);
    float   GetXShift() const;
    void    SetYShift(float shift);
    float   GetYShift() const;
    void    SetXYShift(float shift);
    void    SetXYShift(Vector2 xyShift);
    Vector2 GetXYShift() const;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

private:
    Texture2D texture;
    std::string filePath;
    float rotation;
    float scale;
    float xShift; ///< Texture is drawn at Sprite's (x,y) (top-left corner) - use this to shift the drawing point from there
    float yShift;

    bool textureHasBeenLoaded;
    bool ownsTexture;
    bool autoFits;
};

}

#endif // ITEMS_H
