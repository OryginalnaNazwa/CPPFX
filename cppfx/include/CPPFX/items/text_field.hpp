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
 *  @details Displays the text and allows input when focused. Has border. Has different font object for prompt.
 */
class TextField : public TextItem {
public:
    void GetProperties(std::vector<Property*>& out) override; ///< TextItem's, plus promptFont

    using TextItem::Truncate;
    using TextItem::DrawAlignedText;

    OverrideFont promptFont{this, "promptFont"}; ///< font of the prompt text (use if you want different fonts on prompt and text)
    Colour promptColour{this, "promptColour"}; ///< colour of the prompt text

    TextField() : Item("TextField"), TextItem("TextField"), promptText("Text goes here...") {promptFont.SetFontSize(height / 4.0f); promptColour.SetColour(GRAY); ClearText(); DoNotExpandToTextAutomatically();}

    Callback onSubmit{this, "onSubmit"}; ///< Launches when enter is pressed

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
     *  @brief Sets how thick the blinking cursor is
     *  @param thickness size of the caret
     */
    void SetCaretSize(float thickness);
    float GetCaretSize() const;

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
    float caretSize = 1.0f;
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
    explicit EmbeddedTextField(Item* owner = nullptr, const std::string& id = "") : Item("EmbeddedTextField"), Embedded(owner), TextField() { ID = id; DoNotExpandToTextAutomatically(); }
};

}

#endif // CPPFX_TEXT_FIELD_H
