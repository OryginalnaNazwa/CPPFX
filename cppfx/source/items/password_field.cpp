#include "../../include/CPPFX/items/password_field.hpp"
#include "../../include/CPPFX/macros.hpp"
#include "../../include/CPPFX/properties/font.hpp"
#include <algorithm>  // for min
#include <stdexcept>  // for invalid_argument
#include <raylib.h>

using namespace CPPFX;

std::string PasswordField::ShownFromTo(size_t from, size_t to) const {
    if (IsPasswordVisible()) return StringFromTo(from, to);
    to = std::min(to, Length());
    std::string out;
    for (size_t i = from; i < to; ++i) Font::AppendCodepoint(out, (int)mask);
    return out;
}

void PasswordField::SetMask(char32_t character) {
    mask = character;
    if (!font.HasGlyph((int)mask)) {
        std::string glyph;
        Font::AppendCodepoint(glyph, (int)mask);
        font.AddCharset(glyph);
    }
}

void PasswordField::SetMask(const std::string& character) {
    int size = 0;
    const int cp = GetCodepointNext(character.c_str(), &size);
    if (character.empty() || (size_t)size != character.size()) {
        CPPFX_THROW(std::invalid_argument, "Mask must be exactly one character.");
    }
    SetMask((char32_t)cp);
}

char32_t PasswordField::GetMask() const {
    return mask;
}

void PasswordField::MakePasswordVisible() {
    isPasswordVisible = true;
}

void PasswordField::MakePasswordHidden() {
    isPasswordVisible = false;
}

void PasswordField::SetPasswordVisibility(bool visible) {
    isPasswordVisible = visible;
}

void PasswordField::SwitchPasswordVisibility() {
    isPasswordVisible = !isPasswordVisible;
}

bool PasswordField::IsPasswordVisible() const {
    return isPasswordVisible;
}

std::string PasswordField::GetClassID() {
    return "PasswordField";
}
