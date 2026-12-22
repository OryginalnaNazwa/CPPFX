#ifndef CPPFX_PASSWORD_FIELD_H
#define CPPFX_PASSWORD_FIELD_H

#include <cstddef>  // for size_t
#include <string>   // for string

#include "../base_item.hpp"
#include "text_field.hpp"

/**
 *  @file
 *  @brief Contains PasswordField.
 */

namespace CPPFX {

/**
 *  @class PasswordField
 *  @brief TextField with masked input.
 *  @details The mask character can be changed. Default is '*'.
 */
class PasswordField : public TextField {
public:

    PasswordField() : Item("PasswordField") {promptText = "Password"; ClearText();}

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

    void MakePasswordVisible(); ///< shows the text itself
    void MakePasswordHidden(); ///< shows the mask instead of the text. Default
    void SetPasswordVisibility(bool visible); ///< true - shows the text, false - shows the mask
    void SwitchPasswordVisibility(); ///< shows the text if it was hidden, hides it otherwise
    bool IsPasswordVisible() const; ///< true if the text itself is shown

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

private:
    char32_t mask = U'*'; ///< a character displayed instead of the characters of the text
    bool isPasswordVisible = false; ///< whether the text itself is shown

    std::string ShownFromTo(size_t from, size_t to) const override; ///< masks, unless the password is visible
};

}

#endif // CPPFX_PASSWORD_FIELD_H
