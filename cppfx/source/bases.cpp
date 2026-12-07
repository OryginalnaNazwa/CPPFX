#include "../include/CPPFX/bases.hpp"
#include <algorithm>  // for remove_if, find, sort
#include <compare>    // for operator<
#include <iterator>   // for distance
#include <stdexcept>  // for out_of_range, invalid_argument
#include <limits>    // for numeric_limits
#include <cmath>

using namespace CPPFX;

// --- Text Item ---

std::string TextItem::Truncate(const std::string& text, const Font& font,
                               float maxWidth) const {
    if (font.MeasureTextWidth(text) <= maxWidth) return text;
    std::string truncated;
    const char* ptr = text.c_str();
    while (*ptr != '\0') {
        int size = 0;
        ::GetCodepointNext(ptr, &size);
        const std::string next(ptr, (size > 0) ? size : 1);
        if (font.MeasureTextWidth(truncated + next + "...") > maxWidth) break;
        truncated += next;
        ptr += (size > 0) ? size : 1;
    }
    return truncated + "..."; // customizable truncation mark?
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

void TextItem::SetTextMargin(float margin) {
    if (margin < 0.0f) {
        CPPFX_THROW(std::invalid_argument, "Negative text margin.");
    } else textMargin = margin;
    if (expandsToTextAutomatically) ExpandToText();
}

float TextItem::GetTextMargin() const {
    return textMargin;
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

const std::string& TextItem::DrawAlignedText(const Alignment& alignment,
                                             const std::string& text, const CPPFX::Font& font,
                                             float x, float y, float width, float height) const {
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
    font.DrawText(l.shown, l.position);
    return l.shown;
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

std::string TextItem::GetClassID() {
    return "TextItem";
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

int TextItem::CharacterAt(size_t i) const {
    return (int)text.at(i);
}

size_t TextItem::Length() const { return text.size(); }  // codepoints, not bytes

void TextItem::AppendAtBack(int codepoint) {
    text.push_back((char32_t)codepoint);
    SyncUtf8();
    onChange.Arm();
    if (expandsToTextAutomatically) ExpandToText();
}

std::string TextItem::StringFromTo(size_t from, size_t to) const {
    to = std::min(to, text.size());
    std::string out;
    for (size_t i = from; i < to; ++i) Font::AppendCodepoint(out, (int)text[i]);
    return out;
}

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

void TextItem::SyncUtf8() {
    utf8Cache.clear();
    for (char32_t cp : text) Font::AppendCodepoint(utf8Cache, cp);
}

//--- Container ---

void Container::OrderIfContainer(Item* item) {
    if (auto container = dynamic_cast<Container*>(item)) {
        container->Order();
    }
}

void Container::OrderImmediatelyIfContainer(Item* item) {
    if (auto container = dynamic_cast<Container*>(item)) {
        container->SetPositionsOfItems();
    }
}

void Container::DoNotOrder() {
    needsOrdering = false;
}

void Container::Order() {
    needsOrdering = true;
}

void Container::SetX(float x) {
    Item::SetX(x);
    needsOrdering = true;
}
void Container::SetY(float y) {
    Item::SetY(y);
    needsOrdering = true;
}

void Container::SetWidth(float value) {
    Item::SetWidth(value);
    needsOrdering = true;
}

void Container::SetHeight(float value) {
    Item::SetHeight(value);
    needsOrdering = true;
}

void Container::MakeInvisible() {
    Item::MakeInvisible();
    for (auto& [key, item] : Items) {
        item->MakeInvisible();
    }
}

void Container::MakeVisible() {
    Item::MakeVisible();
    for (auto& [key, item] : Items) {
        item->MakeVisible();
    }
}

void Container::MakeActive() {
    Item::MakeActive();
    for (auto& [key, item] : Items) {
        item->MakeActive();
    }
}

void Container::MakeInactive() {
    Item::MakeInactive();
    for (auto& [key, item] : Items) {
        item->MakeInactive();
    }
}

void Container::Show() {
    Item::Show();
    for (auto& [key, item] : Items) {
        item->Show();
    }
}

void Container::Hide() {
    Item::Hide();
    for (auto& [key, item] : Items) {
        item->Hide();
    }
}

void Container::SetVisible(bool flag) {
    Item::SetVisible(flag);
    for (auto& [key, item] : Items) {
        item->SetVisible(flag);
    }
}

void Container::SetInactive(bool flag) {
    Item::SetInactive(flag);
    for (auto& [key, item] : Items) {
        item->SetInactive(flag);
    }
}

void Container::ConsumeClicks() {
    Item::ConsumeClicks();
    for (auto& [key, item] : Items) {
        item->ConsumeClicks();
    }
}
void Container::LetClicksThrough() {
    Item::LetClicksThrough();
    for (auto& [key, item] : Items) {
        item->LetClicksThrough();
    }
}

void Container::SetToWorld() {
    Item::SetToWorld();
    for (auto& [key, item] : Items) {
        item->SetToWorld();
    }
}

void Container::SetToScreen() {
    Item::SetToScreen();
    for (auto& [key, item] : Items) {
        item->SetToScreen();
    }
}

void Container::AddItem(Item* item) {
    if (!item) {
        CPPFX_THROW(std::invalid_argument, "Null pointer - cannot add item.");
    }
    if (!IsIDTaken(item->GetID())) {
        Items.insert({item->GetID(), item});
        ItemsInDrawingOrder.push_back(item);
    } else {
        CPPFX_THROW(std::invalid_argument, "Item already in container - cannot add item.");
    }
    needsOrdering = true;
}

void Container::RemoveItem(const std::string& ID) {
    if (IsIDTaken(ID)) {
        ItemsInDrawingOrder.erase(std::remove_if(ItemsInDrawingOrder.begin(), ItemsInDrawingOrder.end(),[&ID](const Item* item) { return item->GetID() == ID; }),ItemsInDrawingOrder.end());
        Items.erase(ID);
    } else {
        CPPFX_THROW(std::out_of_range, "Item is not in container - cannot remove item.");
    }
    needsOrdering = true;
}

void Container::RemoveItem(const Item* item) {
    if (item) {
        if (IsIDTaken(item->GetID())) {
            ItemsInDrawingOrder.erase(std::remove_if(ItemsInDrawingOrder.begin(), ItemsInDrawingOrder.end(),[&item](const Item* i) { return i->GetID() == item->GetID(); }),ItemsInDrawingOrder.end());
            Items.erase(item->GetID());
        } else {
            CPPFX_THROW(std::out_of_range, "Item " + item->GetID() + " is not in the container - cannot remove.");
        }
    } else CPPFX_THROW(std::invalid_argument, "Null pointer - cannot remove item.");
    needsOrdering = true;
}

void Container::SafeRemoveItem(const std::string& ID) {
    if (IsIDTaken(ID)) {
        ItemsInDrawingOrder.erase(std::remove_if(ItemsInDrawingOrder.begin(), ItemsInDrawingOrder.end(),
                                [&ID](const Item* item) { return item->GetID() == ID; }), ItemsInDrawingOrder.end());
        Items.erase(ID);
        needsOrdering = true;
    }
}

void Container::SafeRemoveItem(const Item* item) {
    if (item && IsIDTaken(item->GetID())) {
        ItemsInDrawingOrder.erase(std::remove_if(ItemsInDrawingOrder.begin(), ItemsInDrawingOrder.end(),
                                [&item](const Item* i) { return i->GetID() == item->GetID(); }), ItemsInDrawingOrder.end());
        Items.erase(item->GetID());
        needsOrdering = true;
    }
}

bool Container::IsIDTaken(const std::string& ID) const {
    return Items.contains(ID);
}

void Container::DoPassiveAction(float /*elapsedTime*/) {
    if (needsOrdering) {
        SetPositionsOfItems();
        needsOrdering = false; // needs to be here, SetPositionsOfItems is fully virtual.
    }
}

void Container::DrawMyself(float /*elapsedTime*/) const {
    DrawRectangle(xAnchor, yAnchor, width, height, colour.GetColour());
    border.DrawMyself(xAnchor, yAnchor, width, height);
}

void Container::DoFocusAction(float /*elapsedTime*/) {
    Defocus();
    return;
}

void Container::ExpandToChildren() {
    if (Items.empty()) return;

    float maxX = std::numeric_limits<float>::lowest(), maxY = std::numeric_limits<float>::lowest();
    for (const auto& [key, item] : Items) {
        if (item->GetX() + item->GetTotalWidth() > maxX) maxX = item->GetX() + item->GetTotalWidth();
        if (item->GetY() + item->GetTotalHeight() > maxY) maxY = item->GetY() + item->GetTotalHeight();
    }
    if (maxX > xAnchor + width) SetWidth(maxX - xAnchor);
    if (maxY > yAnchor + height) SetHeight(maxY - yAnchor);
}

void Container::FitToChildren() {
    if (Items.empty()) return;

    float maxX = std::numeric_limits<float>::lowest(), maxY = std::numeric_limits<float>::lowest();
    for (const auto& [key, item] : Items) {
        if (item->GetX() + item->GetTotalWidth() > maxX) maxX = item->GetX() + item->GetTotalWidth();
        if (item->GetY() + item->GetTotalHeight() > maxY) maxY = item->GetY() + item->GetTotalHeight();
    }
    SetWidth(maxX - xAnchor);
    SetHeight(maxY - yAnchor);
}

std::string Container::GetClassID() {
    return "Container";
}

// --- Box ---

void Box::SetPadding(float value) {
    Padded::SetPadding(value);
    needsOrdering = true;
}

std::string Box::GetClassID() {
    return "Box";
}

// --- ProgressItem ---

void ProgressItem::DrawMyself(float elapsedTime) const {
    DrawProgress(elapsedTime);
    border.DrawMyself(xAnchor, yAnchor, width, height);
    if (!indefinite && showPercentage) DrawValue();
}

void ProgressItem::DoFocusAction(float /*elapsedTime*/) {
    return;
}

void ProgressItem::SetProgress(float value) {
    if (!(value >= 0.0f && value <= 1.0f)) {
        CPPFX_THROW(std::out_of_range, "Progress (" + std::to_string(value) + ") beyond valid range (0.0f - 1.0f) - cannot set progress.");
    }
    this->value = value;
    MakeDefinite();
}

void ProgressItem::IncreaseProgress(float change) {
    value = std::clamp(value + change, 0.0f, 1.0f);
    MakeDefinite();
}

void ProgressItem::DecreaseProgress(float change) {
    IncreaseProgress(-change);
}

float ProgressItem::GetProgress() const {
    return value;
}

int ProgressItem::GetProgressPercentage() const {
    return GetFilledCount(100);
}

void ProgressItem::MakeIndefinite() {
    indefinite = true;
}

void ProgressItem::MakeDefinite() {
    indefinite = false;
}

void ProgressItem::SetIndefinite(bool flag) {
    indefinite = flag;
}

bool ProgressItem::IsIndefinite() const {
    return indefinite;
}

bool ProgressItem::IsComplete() const {
    if (indefinite) return false;
    return value >= 1.0f;
}

bool ProgressItem::IsNotStarted() const {
    if (indefinite) return false;
    return value <= 0.0f;
}

void ProgressItem::DoDisplayValue() {
    DoShowPercentage();
}

void ProgressItem::DoNotDisplayValue() {
    DoNotShowPercentage();
}

void ProgressItem::SetDisplayValue(bool flag) {
    SetShowingPercentage(flag);
}

bool ProgressItem::IsDisplayingValue() const {
    return IsShowingPercentage();
}

void ProgressItem::DrawValue() const {
    font.DrawAligned(FormatPercentage((float)GetFilledCount(1000) / 1000.0f), Alignment::CENTRE, xAnchor, yAnchor, width, height);
}

int ProgressItem::GetFilledCount(int total) const {
    constexpr float epsilon = 1e-3f; // absorbs float error, e.g. 0.29f * 100 = 28.9999
    return std::clamp((int)std::floor((value * (float)total) + epsilon), 0, total);
}

// --- Chart ---

void Chart::AddElement(const std::string& label, double value) {
    labels.push_back(label);
    values.push_back(value);
}

void Chart::AddElement(double value) {
    values.push_back(value);
}

double Chart::GetElement(const std::string& label) const {
    auto it = std::find(labels.begin(), labels.end(), label);
    if (it != labels.end()) {
        size_t index = std::distance(labels.begin(), it);
        return values[index];
    } else CPPFX_THROW(std::out_of_range, "There is no label " + label + " - unable to get element");
}

double Chart::GetElement(int index) const {
    if (index < 0 || size_t(index) >= values.size()) {
        CPPFX_THROW(std::out_of_range, "Invalid index - cannot get element");
    } else return values[index];
}

void Chart::SetElement(const std::string& label, double newValue) {
    auto it = std::find(labels.begin(), labels.end(), label);
    if (it != labels.end()) {
        size_t index = std::distance(labels.begin(), it);
        values[index] = newValue;
    } else CPPFX_THROW(std::out_of_range, "There is no label " + label + " - unable to set element");
}

void Chart::SetElement(int index, double newValue) {
    if (index < 0 || size_t(index) >= values.size()) {
        CPPFX_THROW(std::out_of_range, "Invalid index - cannot set element");
    } else values[index] = newValue;
}

void Chart::RemoveElement(const std::string& label) {
    auto it = std::find(labels.begin(), labels.end(), label);
    if (it != labels.end()) {
        size_t index = std::distance(labels.begin(), it);
        values.erase(values.begin() + index);
        labels.erase(it);
    } else CPPFX_THROW(std::out_of_range, "There is no label " + label + " - unable to remove element");
}

void Chart::RemoveElement(int index) {
    if (index < 0 || size_t(index) >= values.size()) {
        CPPFX_THROW(std::out_of_range, "Invalid index - cannot remove element");
    } else {
        values.erase(values.begin() + index);
        if (size_t(index) < labels.size()) {
            labels.erase(labels.begin() + index);
        }
    }
}

size_t Chart::GetLabelsSize() const {
    return labels.size();
}

size_t Chart::GetValuesSize() const {
    return values.size();
}

std::string Chart::GetClassID() {
    return "Chart";
}

// --- Shape ---

void Shape::DoFocusAction(float /*elapsedTime*/) {
    return;
}

std::string Shape::GetClassID() {
    return "Shape";
}
