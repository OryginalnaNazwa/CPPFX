#ifndef CPPFX_TEXT_FIELD_H
#define CPPFX_TEXT_FIELD_H

#include <cstddef>   // for size_t
#include <string>    // for string
#include <vector>    // for vector
#include <raylib.h>

#include "../base_item.hpp"
#include "../properties/callback.hpp"
#include "../properties/font.hpp"
#include "../mixins/embedded.hpp"
#include "../bases/text_item.hpp"

/**
 *  @file
 *  @brief Contains TextField and EmbeddedTextField.
 */

namespace CPPFX {

/**
 *  @class TextField
 *  @brief Allows user to enter text into the field.
 *  @details Displays the text and allows input when focused. Has border. The prompt has its own colour and can have its own font.
 */
class TextField : public TextItem {
public:
    using TextItem::Truncate;
    using TextItem::DrawAlignedText;

    OverrideFont promptFont{this, "promptFont"}; ///< font of the prompt text, same as the text's unless set
    Colour promptColour{this, "promptColour"}; ///< colour of the prompt text

    Callback onSubmit{this, "onSubmit"}; ///< Launches when the submit key is pressed, enter by default

    TextField() : Item("TextField"), TextItem("TextField") {promptColour.SetColour(GRAY); ClearText(); DoNotExpandToTextAutomatically();}

    /**
     *  @brief Draws the text field.
     *  @details Draws the box. If it's empty and unfocused, draws the prompt.
     *           Draws the text otherwise. If focused, draws the caret, which blinks unless the field is empty.
     */
    void DrawMyself() const override;
    /**
     *  @brief Handles text input.
     *  @details Pressing the submit key submits the text, defocusing TextField, which also calls onSubmit.
     *           Pressing backspace removes the character before the caret, delete the one after it, and
     *           holding them down removes more. Both call onChange. Left and right arrows move the caret.
     *           Keyboard input is inserted at the caret otherwise, which calls onChange.
     */
    void DoFocusAction(float dt) override;
    void Defocus() override; ///< also resets the blinking

    void SetText(const std::string& text) override; ///< moves the caret
    void ClearText() override; ///< moves the caret

    /**
     *  @brief Sets the text shown while the field is empty and unfocused.
     *  @param text new prompt text
     */
    void SetPromptText(const std::string& text);
    void ClearPromptText(); ///< empties the prompt
    const std::string& GetPromptText() const; ///< text shown while the field is empty and unfocused
    bool IsPromptTextEmpty() const; ///< true if there is no prompt

    /**
     *  @brief Sets the key that submits the text and defocuses.
     *  @param key raylib's key, e.g. KEY_ENTER
     */
    void SetSubmitKey(int key);
    /** @brief Restores the submit key to KEY_ENTER. */
    void RestoreSubmitKey();

    /**
     *  @brief Sets how long the caret stays visible in each blink.
     *  @param time in seconds, default 0.5
     *  @throws std::invalid_argument if time is not positive, NaN or infinite
     */
    void SetCaretShownTime(float time);
    float GetCaretShownTime() const; ///< in seconds
    /**
     *  @brief Sets how long the caret stays hidden in each blink.
     *  @param time in seconds, default 0.5. 0 turns blinking off.
     *  @throws std::invalid_argument if time is negative, NaN or infinite
     */
    void SetCaretHiddenTime(float time);
    float GetCaretHiddenTime() const; ///< in seconds
    /**
     *  @brief Sets how thick the caret is.
     *  @param thickness new thickness, default 1
     *  @throws std::invalid_argument if thickness is negative or NaN
     */
    void SetCaretSize(float thickness);
    float GetCaretSize() const; ///< thickness of the caret

    /**
     *  @see TextItem::Truncate
     *  @details Leaves room for the caret.
     */
    virtual std::string Truncate(const std::string& text, const CPPFX::Font& font, float maxWidth) const override;

    void GetProperties(std::vector<Property*>& out) override; ///< TextItem's, plus promptFont, promptColour

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

protected:
    std::string promptText = "Text goes here..."; ///< string displayed when the text is empty
    size_t caretPosition = 0; ///< character the caret is before, Length() at the end
    size_t firstVisible = 0; ///< first character shown while focused - scrolls to keep the caret visible
    float caretShownTime = 0.5f; ///< in seconds
    float caretHiddenTime = 0.5f; ///< in seconds
    float caretSize = 1.0f; ///< thickness of the caret
    int key_submit = KEY_ENTER; ///< the key that submits and defocuses the field. Default: KEY_ENTER

    /**
     *  @brief Draws the caret.
     *  @param beforeCaret text shown to the left of the caret
     */
    void DrawCaret(const std::string& beforeCaret) const;
    void UpdateScroll(); ///< moves firstVisible so the caret is in view
    size_t VisibleEnd(size_t first) const; ///< one past the last character shown when the window starts at first
    float GetEditWidth() const; ///< width the text can take while focused
    /**
     *  @brief Returns the characters in [from, to) as they are displayed.
     *  @details The text itself by default. Overridden by PasswordField to return masks.
     *  @param from position of the first character
     *  @param to one past the position of the last character
     *  @returns the characters as UTF-8
     */
    virtual std::string ShownFromTo(size_t from, size_t to) const;

    void GetCallbacks(std::vector<Callback*>& out) override; ///< TextItem's, plus onSubmit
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

    void DoFocusAction(float dt) override; ///< only when focused

protected:
    /**
     *  @param owner composite this widget is part of
     *  @param id name of this part, used in error messages
     */
    explicit EmbeddedTextField(Item* owner = nullptr, const std::string& id = "") : Item("EmbeddedTextField"), Embedded(owner) { ID = id; DoNotExpandToTextAutomatically(); }
};

}

#endif // CPPFX_TEXT_FIELD_H
