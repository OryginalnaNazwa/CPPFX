#include "../../include/CPPFX/bases/text_item.hpp"
#include "../../include/CPPFX/macros.hpp"
#include <algorithm>  // for min
#include <stdexcept>  // for invalid_argument
#include <utility>    // for move

using namespace CPPFX;

void TextItem::SetText(const std::string& utf8) {
    std::u32string decoded = DecodeUtf8(utf8);
    if (decoded != text) {
        text = std::move(decoded);
        SyncUtf8();
        onChange.Arm();
    }
    if (expandsToTextAutomatically) TextItem::ExpandToText();
}

void TextItem::ClearText() {
    if (!text.empty()) onChange.Arm();
    text.clear();
    utf8Cache.clear();
}

const std::string& TextItem::GetText() const {
    return utf8Cache;
}

bool TextItem::IsTextEmpty() const {
    return text.empty();
}

void TextItem::InsertAt(size_t i, int cp)  {
    text.insert(i, 1, (char32_t)cp);
    SyncUtf8();
    onChange.Arm();
    if (expandsToTextAutomatically) ExpandToText();
}

void TextItem::RemoveAt(size_t index) {
    if (index >= text.size()) return;
    text.erase(index, 1);
    SyncUtf8();
    onChange.Arm();
}

void TextItem::AppendAtBack(int codepoint) {
    text.push_back((char32_t)codepoint);
    SyncUtf8();
    onChange.Arm();
    if (expandsToTextAutomatically) ExpandToText();
}

int TextItem::CharacterAt(size_t i) const {
    return (int)text.at(i);
}

std::string TextItem::StringFromTo(size_t from, size_t to) const {
    to = std::min(to, text.size());
    std::string out;
    for (size_t i = from; i < to; ++i) Font::AppendCodepoint(out, (int)text[i]);
    return out;
}

size_t TextItem::Length() const { return text.size(); }  // codepoints, not bytes

std::u32string TextItem::DecodeUtf8(const std::string& utf8) {
    std::u32string decoded;
    const char* p = utf8.c_str();
    while (*p) {
        int size = 0;
        decoded.push_back((char32_t)GetCodepointNext(p, &size));
        p += size;
    }
    return decoded;
}

void TextItem::SetTextMargin(float margin) {
    if (margin < 0.0f) {
        CPPFX_THROW(std::invalid_argument, "Negative text margin.");
    } else textMargin = margin;
    if (expandsToTextAutomatically) ExpandToText();
}

float TextItem::GetTextMargin() const {
    return textMargin;
}

void TextItem::ExpandToText() {
    const Vector2 ink = font.GetInkSize(utf8Cache);
    if (ink.x + (2.0f * textMargin) > width) SetWidth(ink.x + (2.0f * textMargin));
    if (ink.y + (2.0f * textMargin) > height) SetHeight(ink.y + (2.0f * textMargin));
}

void TextItem::FitToText() {
    const Vector2 ink = font.GetInkSize(utf8Cache);
    SetWidth(ink.x + (2.0f * textMargin));
    SetHeight(ink.y + (2.0f * textMargin));
}

void TextItem::ExpandToTextAutomatically() {
    expandsToTextAutomatically = true;
}

void TextItem::DoNotExpandToTextAutomatically() {
    expandsToTextAutomatically = false;
}

void TextItem::ShouldExpandToTextAutomatically(bool should) {
    expandsToTextAutomatically = should;
}

bool TextItem::IsExpandingToTextAutomatically() const {
    return expandsToTextAutomatically;
}

void TextItem::DoTruncate() {
    truncates = true;
}

void TextItem::DoNotTruncate() {
    truncates = false;
}

void TextItem::DoTruncation(bool doTruncation) {
    truncates = doTruncation;
}

bool TextItem::DoesTruncate() const {
    return truncates;
}

std::string TextItem::Truncate(const std::string& text, const Font& font,
                               float maxWidth) const {
    return font.Truncate(text, maxWidth); // customizable truncation mark?
}

std::string TextItem::Truncate(const std::string& text, const Font& font) const {
    return Truncate(text, font, GetWidth() - (2.0f * textMargin));
}

std::string TextItem::Truncate(const std::string& text, float maxWidth) const {
    return Truncate(text, font, maxWidth);
}

std::string TextItem::Truncate(const std::string& text) const {
    return Truncate(text, font);
}

std::string TextItem::Truncate() const {
    return Truncate(utf8Cache, font);
}

const std::string& TextItem::DrawAlignedText(const Alignment& alignment,
                                             const std::string& text, const CPPFX::Font& font,
                                             float x, float y, float width, float height, Color tint) const {
    TextLayout& l = textLayout;
    const Font::LayoutKey key = font.GetLayoutKey();
    const Alignment::Alignments a = alignment.GetAlignment();

    if (!l.valid || l.font != key || l.alignment != a || l.truncates != truncates
        || l.x != x || l.y != y || l.width != width || l.height != height || l.text != text) {
        l.shown = truncates ? Truncate(text, font, width) : text;
        const Vector2 ink = font.GetInkSize(l.shown);
        const Vector2 inkTopLeft = alignment.GetAlignedXY(x, y, width, height, ink.x, ink.y);
        l.position = Vector2{inkTopLeft.x, inkTopLeft.y - font.GetCapOffset()};
        l.text = text;
        l.font = key;
        l.x = x; l.y = y; l.width = width; l.height = height;
        l.alignment = a;
        l.truncates = truncates;
        l.valid = key.drawable; // measuring before InitWindow gives 0, don't keep that
    }
    font.DrawText(l.shown, l.position, tint);
    return l.shown;
}

const std::string& TextItem::DrawAlignedText(const Alignment& alignment,
                                             const std::string& text, const CPPFX::Font& font,
                                             float x, float y, float width, float height) const {
    return DrawAlignedText(alignment, text, font, x, y, width, height, font.colour);
}

const std::string& TextItem::DrawAlignedText(const Alignment& alignment,
                                             const std::string& text, const Font& font) const {
    return DrawAlignedText(alignment, text, font,
                           xAnchor + textMargin, yAnchor + textMargin,
                           width  - (2.0f * textMargin),
                           height - (2.0f * textMargin));
}

const std::string& TextItem::DrawAlignedText(const Alignment& alignment,
                                             float x, float y, float width, float height) const {
    return DrawAlignedText(alignment, utf8Cache, font, x, y, width, height);
}

const std::string& TextItem::DrawAlignedText(const Alignment& alignment) const {
    return DrawAlignedText(alignment, utf8Cache, font);
}

void TextItem::GetProperties(std::vector<Property*>& out) {
    Item::GetProperties(out);
    out.insert(out.end(), {&font});
}

std::string TextItem::GetClassID() {
    return "TextItem";
}

void TextItem::SyncUtf8() {
    utf8Cache.clear();
    for (char32_t cp : text) Font::AppendCodepoint(utf8Cache, cp);
}
