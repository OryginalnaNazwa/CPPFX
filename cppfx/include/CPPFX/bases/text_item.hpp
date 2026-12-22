#ifndef CPPFX_TEXT_ITEM_H
#define CPPFX_TEXT_ITEM_H

#include <cstddef>   // for size_t
#include <string>    // for string, u32string
#include <raylib.h>

#include "../base_item.hpp"
#include "../properties/alignment.hpp"
#include "../properties/font.hpp"

/**
 *  @file
 *  @brief Contains TextItem.
 */

namespace CPPFX {

/**
 *  @class TextItem
 *  @brief Base for widgets that display text.
 */
class TextItem : public virtual Item {
public:
    void GetProperties(std::vector<Property*>& out) override; ///< Item's, plus font

    Font font{this, "font"}; ///< font of the text

    /**
     *  @brief Expands the width and height to accommodate text.
     *  @details Only grows. Includes the text margin on every side. Calls onResize if the dimensions changed.
     */
    virtual void ExpandToText();

    /**
     *  @brief Expands or shrinks width and height to the text dimensions.
     *  @details Includes the text margin on every side. Calls onResize if the dimensions changed.
     */
    virtual void FitToText();

    /**
     *  @brief Sets text
     *  @details Expands the item if it expands to text automatically. Calls onChange if the text changed.
     *  @param text new text to be set
     */
    virtual void SetText(const std::string& text);
    /**
     *  @brief Empties the text.
     */
    virtual void ClearText();
    /**
     *  @brief Returns text.
     *  @returns text
     */
    virtual const std::string& GetText() const;
    /**
     *  @brief Checks whether the text is empty.
     *  @returns true if text is an empty string
     */
    virtual bool IsTextEmpty() const;

    /**
     *  @brief Sets the distance between the item's edge and the text, on every side.
     *  @details Expands the item if it expands to text automatically.
     *  @param margin new value
     *  @throws std::invalid_argument if margin is negative.
     */
    virtual void SetTextMargin(float margin);
    /**
     *  @brief Returns text margin
     *  @returns text margin
     */
    virtual float GetTextMargin() const;

    /**
     *  @brief Makes the item grow to fit its text whenever the text or text margin changes.
     *  @details Only ever grows - the item never shrinks back once the text gets shorter. Default.
     */
    void ExpandToTextAutomatically();
    /**
     *  @brief Stops the automatic expansion.
     *  @details Text too long for the current dimensions gets truncated instead.
     */
    void DoNotExpandToTextAutomatically();
    /**
     *  @brief Sets whether the item expands to its text on its own.
     *  @param should true - expands, false - truncates
     */
    void ShouldExpandToTextAutomatically(bool should);
    /**
     *  @brief Checks whether the item expands to its text on its own.
     *  @returns true if expanding automatically
     */
    bool IsExpandingToTextAutomatically() const;

    /**
     *  @brief Draws text aligned within an arbitrary box.
     *  @details The raw version: everything is a parameter. Truncates first if
     *           the item truncates, so what gets measured for placement is what
     *           actually gets drawn. Use it for text outside the item's own
     *           bounds, such as CheckBox labels.
     *
     *           Alignment is a parameter rather than a member because it means
     *           different things in different widgets - within the box for a
     *           Label, but which side of the box for a CheckBox.
     *
     *           The layout is kept between frames and only redone when the
     *           text, font, box, alignment or truncation changes, so
     *           Truncate overrides should depend only on their arguments.
     *  @param alignment where to place the text within the box
     *  @param text text to draw
     *  @param font font to draw it with
     *  @param x left edge of the box
     *  @param y top edge of the box
     *  @param width width of the box
     *  @param height height of the box
     *  @param tint colour of the text
     *  @returns The string actually drawn, truncated or not. Valid until the
     *           next DrawAlignedText call on this item.
     *  @see Alignment::GetAlignedXY
     *  @see Font::DrawTextAt
     */
    virtual const std::string& DrawAlignedText(const Alignment& alignment,
                                               const std::string& text, const CPPFX::Font& font,
                                               float x, float y, float width, float height, Color tint) const;
    /**
     *  @overload
     *  @brief Draws text within an arbitrary box, in the font's colour.
     */
    virtual const std::string& DrawAlignedText(const Alignment& alignment,
                                               const std::string& text, const CPPFX::Font& font,
                                               float x, float y, float width, float height) const;
    /**
     *  @brief Draws given text within this item's box.
     *  @details For a second text and font, such as TextField's prompt.
     *  @param alignment where to place the text within the box
     *  @param text text to draw
     *  @param font font to draw it with
     *  @returns The string actually drawn, truncated or not.
     */
    virtual const std::string& DrawAlignedText(const Alignment& alignment,
                                               const std::string& text, const CPPFX::Font& font) const;
    /**
     *  @overload
     *  @brief Draws this item's text within an arbitrary box.
     */
    virtual const std::string& DrawAlignedText(const Alignment& alignment,
                                               float x, float y, float width, float height) const;
    /**
     *  @brief Draws this item's text within its own box.
     *  @details The usual one. Box is the item's anchors and dimensions, minus
     *           text margin on every side.
     *  @param alignment where to place the text within the box
     *  @returns The string actually drawn, truncated or not.
     */
    virtual const std::string& DrawAlignedText(const Alignment& alignment) const;

    /**
     *  @brief Makes the item cut text too long for its box.
     *  @details Default. Cut text ends in an ellipsis.
     */
    void DoTruncate();
    /**
     *  @brief Stops the item cutting text too long for its box.
     *  @details Text overflows the box instead.
     */
    void DoNotTruncate();
    /**
     *  @brief Sets whether the item cuts text too long for its box.
     *  @param doTruncation true - truncates, false - overflows
     */
    void DoTruncation(bool doTruncation);
    /**
     *  @brief Checks whether the item cuts text too long for its box.
     *  @returns true if truncating
     */
    bool DoesTruncate() const;

    /**
     *  @brief Cuts text to fit a width, ending it with an ellipsis.
     *  @details Walks whole codepoints, so multi-byte characters are never
     *           split in half. Returns the text unchanged if it already fits.
     *  @param text text to cut
     *  @param font font it will be drawn with; different fonts fit differently
     *  @param maxWidth width to fit into
     *  @returns The text, cut and suffixed with an ellipsis if it did not fit.
     *  @see Font::MeasureTextWidth
     *  @note This one should be overridden, others route to it.
     */
    virtual std::string Truncate(const std::string& text, const CPPFX::Font& font, float maxWidth) const;
    /**
     *  @brief Cuts text to fit this item's box.
     *  @param text text to cut
     *  @param font font it will be drawn with
     *  @returns The text, cut if it did not fit.
     */
    virtual std::string Truncate(const std::string& text, const CPPFX::Font& font) const;
    /**
     *  @brief Cuts text to fit a width, using this item's font.
     *  @param text text to cut
     *  @param maxWidth width to fit into
     *  @returns The text, cut if it did not fit.
     */
    virtual std::string Truncate(const std::string& text, float maxWidth) const;
    /**
     *  @brief Cuts text to fit this item's box, using this item's font.
     *  @param text text to cut
     *  @returns The text, cut if it did not fit.
     */
    virtual std::string Truncate(const std::string& text) const;
    /**
     *  @brief Cuts this item's own text to fit its own box.
     *  @returns The text, cut if it did not fit.
     */
    virtual std::string Truncate() const; // optional overflow message?

    /**
     *  @brief Inserts a character at a position.
     *  @details Positions count characters (codepoints), not bytes. Calls onChange.
     *  @param i position to insert at; Length() appends
     *  @param cp codepoint to insert
     *  @throws std::out_of_range if i is greater than Length()
     */
    void InsertAt(size_t i, int cp);
    /**
     *  @brief Removes the character at a position.
     *  @details Positions count characters (codepoints), not bytes. Calls onChange
     *           if a character was removed. Does nothing if index is out of range,
     *           so RemoveAt(Length() - 1) is safe on empty text.
     *  @param index position of the character to remove
     */
    void RemoveAt(size_t index);
    /**
     *  @brief Returns the character at a position.
     *  @param i position, counted in characters (codepoints)
     *  @returns the codepoint at i
     *  @throws std::out_of_range if i is not less than Length()
     */
    int CharacterAt(size_t i) const;
    /**
     *  @brief Returns the number of characters in the text.
     *  @details Counts codepoints, not bytes - "ąćż" has a length of 3,
     *           even though its UTF-8 form is 6 bytes.
     *  @returns number of codepoints
     */
    size_t Length() const;
    /**
     *  @brief Appends a character to the end of the text.
     *  @details Calls onChange.
     *  @param codepoint codepoint to append, e.g. from GetCharPressed()
     */
    void AppendAtBack(int codepoint);
    /**
     *  @brief Returns the characters in [from, to) as UTF-8.
     *  @details Positions count characters (codepoints), not bytes. to is clamped to Length().
     *  @param from position of the first character
     *  @param to one past the position of the last character
     *  @returns the characters, empty if from is not less than to
     */
    std::string StringFromTo(size_t from, size_t to) const;

    /**
     *  @brief Decodes a UTF-8 string into codepoints.
     *  @param utf8 UTF-8 encoded text
     *  @returns one element per codepoint
     */
    static std::u32string DecodeUtf8(const std::string& utf8);

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

protected:
    /**
     *  @brief Constructor for derived text widgets.
     *  @details Sets font size to a quarter of the height.
     *  @param i fxID of the new item, also its initial text
     */
    explicit TextItem(const std::string& i) : Item(i), text(DecodeUtf8(i)), utf8Cache(i) { font.SetFontSize(height / 4.0f); }
    /**
     *  @brief Constructor for derived text widgets with different dimensions than the default ones.
     *  @param i fxID of the new item, also its initial text
     *  @param w width
     *  @param h height
     */
    TextItem(const std::string& i, float w, float h) : Item(i, w, h), text(DecodeUtf8(i)), utf8Cache(i) {}

    float textMargin = 10.0f;               ///< distance from the item's edge to the text, on every side
    bool expandsToTextAutomatically = true; ///< whether it expands its dimensions to the text's
    bool truncates = true;                  ///< whether text too long for the box is cut

    /**
     *  @brief Rebuilds the UTF-8 copy of the text.
     *  @details Every function that changes text must call it, otherwise
     *           drawing, measuring and GetText() see stale text.
     */
    void SyncUtf8();

private:
    std::u32string text;   ///< displayed text, one element per codepoint - for editing by position
    std::string utf8Cache; ///< UTF-8 copy of text - what Font and raylib get; kept in sync by SyncUtf8()

    /**
     *  @brief What DrawAlignedText laid out last.
     *  @details One per item: an item drawing several strings a frame lays out
     *           each of them every frame, as if there was no cache.
     */
    struct TextLayout {
        std::string text;                 ///< text as given
        std::string shown;                ///< text as drawn, truncated or not
        Font::LayoutKey font;             ///< font it was measured with
        float x = 0.0f, y = 0.0f, width = 0.0f, height = 0.0f; ///< box it was placed in
        Vector2 position{};               ///< top-left of the line box, where DrawTextEx draws
        Alignment::Alignments alignment = Alignment::TOP_LEFT; ///< alignment it was placed with
        bool truncates = false;           ///< whether it was allowed to cut the text
        bool valid = false;               ///< false until something was laid out with a usable font
    };
    mutable TextLayout textLayout; ///< kept between frames, see TextLayout
};

}

#endif // CPPFX_TEXT_ITEM_H
