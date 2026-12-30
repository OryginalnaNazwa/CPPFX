#include "../../include/CPPFX/items/text_field.hpp"
#include "../../include/CPPFX/macros.hpp"
#include "../../include/CPPFX/properties/alignment.hpp"
#include "../../include/CPPFX/mixins/numeric_value.hpp"
#include <cmath>      // for fmod
#include <stdexcept>  // for invalid_argument

using namespace CPPFX;

void TextField::DrawMyself() const {
    border.DrawMyself(xAnchor, yAnchor, width, height);
    DrawRectangleRec(::Rectangle{xAnchor, yAnchor, width, height}, colour.GetColour());

    if (IsTextEmpty()) {
        if (!IsPromptTextEmpty() && !IsFocused()) {
            DrawAlignedText(Alignment::CENTRE_LEFT, promptText, promptFont.GetOr(font),
                xAnchor + textMargin, yAnchor + textMargin,
                width - (2.0f * textMargin), height - (2.0f * textMargin), promptColour);
        } else if (IsFocused()) {
            DrawCaret("");
        }
    } else if (!IsFocused()) {
        DrawAlignedText(Alignment::CENTRE_LEFT, ShownFromTo(0, Length()), font);
    } else {
        const size_t lastVisible = VisibleEnd(firstVisible);
        const std::string left = (firstVisible > 0) ? "..." : "";
        const std::string right = (lastVisible < Length()) ? "..." : "";
        DrawAlignedText(Alignment::CENTRE_LEFT,
                        left + ShownFromTo(firstVisible, lastVisible) + right, font);
        if (timer < caretShownTime) {
            DrawCaret(left + ShownFromTo(firstVisible, caretPosition));
        }
    }
}

void TextField::DoFocusAction(float dt) {
    if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) {
        if (caretPosition > 0) RemoveAt(--caretPosition);
    } else if (IsKeyPressed(key_submit)) {
        onSubmit.Arm();
        Defocus();
    } else if (IsKeyPressed(KEY_DELETE) || IsKeyPressedRepeat(KEY_DELETE)) {
        if (caretPosition < Length()) RemoveAt(caretPosition);
    } else if (IsKeyPressed(KEY_LEFT) || IsKeyPressedRepeat(KEY_LEFT)) {
        if (caretPosition > 0) --caretPosition;
    } else if (IsKeyPressed(KEY_RIGHT) || IsKeyPressedRepeat(KEY_RIGHT)) {
        if (caretPosition < Length()) ++caretPosition;
    } else {
        int ch = GetCharPressed();
        while (ch > 0) {
            InsertAt(caretPosition++, ch);
            ch = GetCharPressed();
        }
    }
    timer = std::fmod(timer + dt, caretShownTime + caretHiddenTime);
    UpdateScroll();
}

void TextField::Defocus() {
    Item::Defocus();
    timer = 0.0f;
}

void TextField::SetText(const std::string& text) {
    TextItem::SetText(text);
    caretPosition = Length();
    UpdateScroll();
}

void TextField::ClearText() {
    TextItem::ClearText();
    caretPosition = 0;
    firstVisible = 0;
}

void TextField::SetPromptText(const std::string& text) {
    promptText = text;
}

void TextField::ClearPromptText() {
    promptText = "";
}

const std::string& TextField::GetPromptText() const {
    return promptText;
}

bool TextField::IsPromptTextEmpty() const {
    return promptText.empty();
}

void TextField::SetSubmitKey(int key)      { key_submit = key; }
void TextField::RestoreSubmitKey()         { key_submit = KEY_ENTER; }

void TextField::SetCaretShownTime(float time) {
    if (!NumericValue::IsValidValue(time) || time <= 0.0f) {
        CPPFX_THROW(std::invalid_argument, "caret shown time must be a positive finite number.");
    }
    caretShownTime = time;
}

float TextField::GetCaretShownTime() const {
    return caretShownTime;
}

void TextField::SetCaretHiddenTime(float time) {
    if (!NumericValue::IsValidValue(time) || time < 0.0f) {
        CPPFX_THROW(std::invalid_argument, "caret hidden time must be a non-negative finite number.");
    }
    caretHiddenTime = time;
}

float TextField::GetCaretHiddenTime() const {
    return caretHiddenTime;
}

void TextField::SetCaretSize(float thickness) {
    if (!(thickness >= 0.0f)) CPPFX_THROW(std::invalid_argument, "Caret thickness set to invalid value.");
    caretSize = thickness;
}

float TextField::GetCaretSize() const {
    return caretSize;
}

std::string TextField::Truncate(const std::string& text, const CPPFX::Font& font, float maxWidth) const {
    return TextItem::Truncate(text, font, maxWidth - caretSize);
}

void TextField::GetProperties(std::vector<Property*>& out) {
    TextItem::GetProperties(out);
    out.insert(out.end(), {&promptFont, &promptColour});
}

std::string TextField::GetClassID() {
    return "TextField";
}

void TextField::DrawCaret(const std::string& beforeCaret) const {
    const float x = std::round(xAnchor + textMargin + font.MeasureTextWidth(beforeCaret));
    const float h = font.GetFontSize();
    const float y = std::round(yAnchor + (height - h) / 2.0f);
    DrawRectangleRec({x, y, caretSize, h}, font.colour.GetColour());
}

void TextField::UpdateScroll() {
    // caret moved left out of view
    if (firstVisible > caretPosition) firstVisible = caretPosition;
    // caret moved right out of view
    while (firstVisible < caretPosition && caretPosition > VisibleEnd(firstVisible)) {
        ++firstVisible;
    }
    // text got shorter - slide back while everything to the end still fits
    while (firstVisible > 0 && VisibleEnd(firstVisible - 1) == Length()) {
        --firstVisible;
    }
}

size_t TextField::VisibleEnd(size_t first) const {
    const float available = GetEditWidth();
    const std::string left = (first > 0) ? "..." : "";
    if (font.MeasureTextWidth(left + ShownFromTo(first, Length())) <= available) return Length();
    size_t last = first;
    while (last < Length() &&
           font.MeasureTextWidth(left + ShownFromTo(first, last + 1) + "...") <= available) {
        ++last;
    }
    return last;
}

float TextField::GetEditWidth() const {
    return width - (2.0f * textMargin) - caretSize;
}

std::string TextField::ShownFromTo(size_t from, size_t to) const {
    return StringFromTo(from, to);
}

void TextField::GetCallbacks(std::vector<Callback*>& out) {
    TextItem::GetCallbacks(out);
    out.push_back(&onSubmit);
}

void EmbeddedTextField::DoFocusAction(float dt) {
    if (IsFocused()) TextField::DoFocusAction(dt);
}
