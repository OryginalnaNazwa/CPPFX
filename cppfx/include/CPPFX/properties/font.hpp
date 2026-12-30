#ifndef CPPFX_FONT_H
#define CPPFX_FONT_H

#include <memory>     // for shared_ptr
#include <optional>   // for optional, nullopt
#include <set>        // for set
#include <stdexcept>  // for invalid_argument
#include <string>     // for string
#include <vector>     // for vector
#include <raylib.h>

#include "../macros.hpp"
#include "alignment.hpp"
#include "colour.hpp"
#include "property.hpp"

/**
 *  @file
 *  @brief Contains Font and OverrideFont.
 */

namespace CPPFX {

/**
 *  @class Font
 *  @brief Wrapper over raylib's fonts. Draws and measures text itself.
 *  @details Holds everything DrawTextEx needs except the position and the text:
 *           the glyph atlas, size, spacing and tint. Widgets call DrawText and
 *           MeasureText on it rather than unpacking it into raylib calls.
 *
 *           The atlas is reference counted. Load once, assign the Font to as
 *           many widgets as you like, and it is unloaded exactly once when the
 *           last of them is gone.
 *
 *           When no font has been loaded it falls back to raylib's default
 *           font, so a default constructed Font is always drawable.
 *  @see raylib's %DrawTextEx
 */
class Font : public Property {
public:
    Colour colour{owner, MemberID("colour")}; ///< tint of the text, black by default

    /**
     *  @enum Charset
     *  @brief Ready-made codepoint sets for LoadFont.
     *  @details Every preset includes printable ASCII. LATIN_EXTENDED is the
     *           default and covers Polish, Czech, Hungarian, Croatian,
     *           Romanian, Turkish, the Baltics and the Nordics.
     */
    enum class Charset {
        ASCII,           ///< U+0020-U+007E, 95 glyphs
        LATIN_1,         ///< ASCII + U+00A0-U+00FF
        LATIN_EXTENDED,  ///< LATIN_1 + U+0100-U+017F (default)
        CYRILLIC,        ///< ASCII + U+0400-U+04FF
        GREEK            ///< ASCII + U+0370-U+03FF
    };

    /**
     *  @brief Everything text measurement depends on.
     *  @details Two fonts with equal keys measure any text the same, so a
     *           widget can keep a layout until its font's key changes.
     */
    struct LayoutKey {
        unsigned long long atlas = 0; ///< which atlas; 0 is raylib's default font
        float size = 0.0f;            ///< font size
        float spacing = 0.0f;         ///< resolved horizontal spacing
        float lineSpacing = 0.0f;     ///< extra gap between lines
        bool drawable = false;        ///< false before InitWindow, when measuring gives 0
        bool operator==(const LayoutKey&) const = default;
    };

    /**
     *  @brief Default constructor.
     *  @details Sets font's size to 20, colour to black and charset to
     *           LATIN_EXTENDED. Does not touch the GPU, so it is safe to
     *           construct before InitWindow.
     */
    explicit Font(Item* owner = nullptr, const std::string& ID = "") : Property("Font", owner, ID) {
        AppendPreset(codepoints, Charset::LATIN_EXTENDED);
        NormaliseCharset(codepoints);
        colour.SetColour(BLACK);
    }

    /**
     *  @brief Constructor for custom size.
     *  @param fS size of the font to be set.
     *  @throws std::invalid_argument if the size is negative.
     *  @note Prints a warning if size is 0.
     */
    explicit Font(float fS) : Font() {
        if (fS < 0.0f) {
            CPPFX_THROW_PROPERTY(std::invalid_argument, "Negative font size.");
        }
        if (fS == 0.0f) {
            CPPFX_WARN("Font size set to 0. It will not be visible.");
        }
        fontSize = fS;
    }

    /**
     *  @brief Constructor for custom colour.
     *  @param c colour to be set.
     */
    explicit Font(Color c) : Font() {
        colour.SetColour(c);
    }

    /**
     *  @brief Constructor for custom size and colour.
     *  @param fS size of the font to be set.
     *  @param c colour to be set.
     *  @throws std::invalid_argument if the size is negative.
     *  @note Prints a warning if size is 0.
     */
    explicit Font(float fS, Color c) : Font(fS) {
        colour.SetColour(c);
    }

    /**
     *  @brief Sets the file path for later loading.
     *  @param path path to the file; file name
     *  @throws std::invalid_argument if path is empty
     */
    void SetFilePath(const std::string& path);
    /**
     *  @brief Gets the stored file path.
     *  @returns Path LoadFont() will load from. Empty if none is set.
     */
    const std::string& GetFilePath() const;
    /**
     *  @brief Clears the stored file path.
     *  @details Doesn't unload the current font.
     */
    void ClearFilePath();

    /**
     *  @brief Loads the font from the stored path.
     *  @details Wrapper over raylib's LoadFontEx, using the stored charset and
     *           load size. Must be called after InitWindow.
     *  @see raylib's %LoadFontEx
     *  @throws std::runtime_error if the path is empty or the font did not load.
     *  @note Prints a warning listing any requested glyphs the file lacks.
     */
    void LoadFont();
    /**
     *  @brief Loads the font from the parameter.
     *  @details Doesn't update the stored path.
     *  @param fileName path to the file
     *  @throws std::invalid_argument if fileName is empty
     *  @throws std::runtime_error if the font did not load properly.
     *  @note Prints a warning listing any requested glyphs the file lacks.
     */
    void LoadFont(const std::string& fileName);
    /**
     *  @brief Releases this Font's share of the atlas.
     *  @details Falls back to the default font afterwards. The atlas itself is
     *           only unloaded once every Font sharing it has done the same, so
     *           this never pulls the texture out from under another widget.
     *  @see ::UnloadFont
     */
    void UnloadFont();
    /**
     *  @brief Gets the path the current atlas was loaded from.
     *  @details Empty when the default font is in use or the atlas was
     *           borrowed via SetFont. Unlike GetFilePath this reflects what
     *           is loaded, not what would load next.
     *  @returns path of the loaded file
     */
    const std::string& GetLoadedPath() const;

    /**
     *  @brief Checks if a font has been loaded and is valid.
     *  @returns true if this Font holds a valid atlas. False means the default
     *           font is in use, which still draws.
     *  @see ::IsFontValid
     */
    bool IsFontValid() const;
    /**
     *  @brief Checks whether the default font is being used.
     *  @returns true if no font has been loaded.
     */
    bool IsDefaultFont() const;
    /**
     *  @brief Counts how many Fonts currently share this atlas.
     *  @details Mostly for debugging. 0 means the default font is in use.
     *  @returns Reference count.
     */
    long GetShareCount() const;
    /**
     *  @brief Checks whether both fonts draw from the same atlas.
     *  @details Two fonts using the default font share it too.
     *  @param other the font to compare against
     *  @returns true if they share an atlas
     */
    bool IsSharingAtlas(const Font& other) const;

    /**
     *  @brief Sets the font from an already loaded raylib font.
     *  @details Assumes the atlas is owned elsewhere, so it is never unloaded
     *           from here. Unload it wherever you loaded it.
     *  @param font new font to be used by this one.
     *  @throws std::invalid_argument if the new font is not valid.
     */
    void SetFont(const ::Font& font);
    /**
     *  @brief Gets the raylib font actually used for drawing.
     *  @returns The loaded atlas, or the default font if none was loaded.
     */
    ::Font GetFont() const;
    /**
     *  @brief Same as UnloadFont.
     *  @see UnloadFont
     */
    void ClearFont();

    /**
     *  @brief Sets font size.
     *  @param size size to be set.
     *  @throws std::invalid_argument if the size is negative.
     *  @note Prints a warning if size is 0.
     */
    void SetFontSize(float size);
    /**
     *  @brief Gets font size.
     *  @details This is the em size, the numerator of fontSize / baseSize. It
     *           is the height of the line box, not of any particular letter.
     *           For the height a reader actually sees, use GetCapHeight.
     *  @returns Size of the font.
     */
    float GetFontSize() const;

    /**
     *  @brief Sets the size the glyph atlas is rasterised at.
     *  @details Independent of font size. Drawing far above the load size looks
     *           blurry, far below it wastes memory. 0 means "match font size at
     *           load time". Reloads the font if one is already loaded from a path.
     *  @param size load size, or 0 for automatic
     *  @throws std::invalid_argument if size is negative.
     */
    void SetLoadSize(int size);
    /**
     *  @brief Gets the requested load size.
     *  @returns Load size, or 0 for automatic.
     */
    int GetLoadSize() const;
    /**
     *  @brief Gets the size the current atlas was actually rasterised at.
     *  @returns baseSize of the raylib font in use.
     */
    int GetBaseSize() const;

    /**
     *  @brief Sets horizontal spacing between characters.
     *  @details Negative values mean automatic, which reproduces raylib's
     *           DrawText spacing of fontSize / 10.
     *  @param spacing spacing in pixels, or a negative value for automatic
     */
    void SetSpacing(float spacing);
    /**
     *  @brief Gets the spacing actually used for drawing.
     *  @returns Spacing in pixels, with automatic already resolved.
     */
    float GetSpacing() const;
    /**
     *  @brief Sets spacing to automatic.
     *  @see SetSpacing
     */
    void SetAutoSpacing();
    /**
     *  @brief Checks whether spacing is automatic.
     *  @returns true if automatic.
     */
    bool IsAutoSpacing() const;

    /**
     *  @brief Sets extra vertical gap between lines of multiline text.
     *  @param spacing extra pixels between lines; 0 means lines sit exactly
     *         fontSize apart
     */
    void SetLineSpacing(float spacing);
    /**
     *  @brief Gets the extra vertical gap between lines.
     *  @returns Extra pixels between lines.
     */
    float GetLineSpacing() const;

    /**
     *  @brief Sets the charset from a preset.
     *  @details Reloads the font if one is already loaded from a path.
     *  @param preset the preset to use
     */
    void SetCharset(Charset preset);
    /**
     *  @brief Sets the charset from a sample of text.
     *  @details Every distinct character in the sample is baked into the atlas,
     *           on top of ASCII. Reloads the font if one is already loaded from
     *           a path. E.g SetCharset("ĄąĆćĘęŁłŃńÓóŚśŹźŻż").
     *  @param sampleText text containing the characters that must be renderable
     *  @throws std::invalid_argument if sampleText is empty
     *  @see raylib's %LoadCodepoints
     */
    void SetCharset(const std::string& sampleText);
    /**
     *  @brief Sets the charset from raw Unicode codepoints.
     *  @details The escape hatch. Prefer the preset or sample text overloads.
     *           Reloads the font if one is already loaded from a path.
     *  @param codepoints codepoints to bake into the atlas
     *  @throws std::invalid_argument if codepoints is empty
     */
    void SetCharset(const std::vector<int>& codepoints);
    /**
     *  @brief Adds a preset to the current charset.
     *  @details Reloads the font if one is already loaded from a path.
     *  @param preset the preset to add
     */
    void AddCharset(Charset preset);
    /**
     *  @brief Adds a sample of text to the current charset.
     *  @details Reloads the font if one is already loaded from a path.
     *  @param sampleText text containing the characters to add
     *  @throws std::invalid_argument if sampleText is empty
     */
    void AddCharset(const std::string& sampleText);
    /**
     *  @brief Gets the charset.
     *  @returns Sorted, deduplicated codepoints.
     */
    std::vector<int> GetCharset() const;
    /**
     *  @brief Resets the charset to LATIN_EXTENDED.
     *  @details Reloads the font if one is already loaded from a path.
     */
    void ClearCharset();

    /**
     *  @brief Checks whether a single codepoint can actually be drawn.
     *  @details Catches both a codepoint missing from the atlas and one baked
     *           in as a blank because the font file had no such glyph.
     *  @param codepoint codepoint to check
     *  @returns true if the glyph will render as itself
     */
    bool HasGlyph(int codepoint) const;
    /**
     *  @brief Finds every codepoint in the text this font cannot draw.
     *  @param text text to check
     *  @returns Sorted, deduplicated missing codepoints. Empty if all fine.
     */
    std::vector<int> FindMissingGlyphs(const std::string& text) const;
    /**
     *  @brief Checks whether the whole string can be drawn.
     *  @param text text to check
     *  @returns true if every character will render as itself
     */
    bool CanRender(const std::string& text) const;
    /**
     *  @brief Checks the loaded atlas against the requested charset.
     *  @details Run after loading to find glyphs the font file simply lacks.
     *  @returns Codepoints that were requested but came back blank.
     */
    std::vector<int> ValidateCharset() const;
    /**
     *  @brief Warns once per missing codepoint found in the text.
     *  @details Meant for text mutation points such as SetText, not for the
     *           draw loop. Does nothing under NDEBUG.
     *  @param text text to check
     *  @param context item ID or similar, included in the message
     */
    void WarnAboutMissingGlyphs(const std::string& text,
                                const std::string& context = "") const;

    /**
     *  @brief Draws text with this font.
     *  @details Wrapper over DrawTextEx, using this font's size, spacing and
     *           colour. Position is the top-left of the text's line box.
     *  @param text text to draw
     *  @param x left edge
     *  @param y top of the line box
     *  @see raylib's %DrawTextEx
     */
    void DrawText(const std::string& text, float x, float y) const;
    /**
     *  @overload
     */
    void DrawText(const std::string& text, Vector2 position) const;
    /**
     *  @overload
     *  @param text text to draw
     *  @param x left edge
     *  @param y top of the line box
     *  @param tint colour to use instead of this font's colour
     */
    void DrawText(const std::string& text, float x, float y, Color tint) const;
    /**
     *  @overload
     *  @param text text to draw
     *  @param position top-left of the line box
     *  @param tint colour to use instead of this font's colour
     */
    void DrawText(const std::string& text, Vector2 position, Color tint) const;
    /**
     *  @brief Draws rotated text.
     *  @details Uses this font's colour.
     *  @param text text to draw
     *  @param position top-left of the line box
     *  @param origin rotation origin, relative to position
     *  @param rotation rotation in degrees
     *  @see raylib's %DrawTextPro
     */
    void DrawTextPro(const std::string& text, Vector2 position,
                     Vector2 origin, float rotation) const;

    /**
     *  @brief Draws text anchored by the top-left of its visible ink.
     *  @details Unlike DrawText, which anchors the line box, this compensates
     *           for the empty space above the capitals. Pair it with
     *           Alignment and GetInkSize.
     *  @param text text to draw
     *  @param inkTopLeft where the top-left of the visible text should land
     */
    void DrawTextAt(const std::string& text, Vector2 inkTopLeft) const;
    /**
     *  @overload
     *  @param text text to draw
     *  @param inkTopLeft where the top-left of the visible text should land
     *  @param tint colour to use instead of this font's colour
     */
    void DrawTextAt(const std::string& text, Vector2 inkTopLeft,
                    Color tint) const;

    /**
     *  @brief Draws text aligned within a box.
     *  @details Places the visible ink, not the line box, so text sits where a
     *           reader expects it. Alignment is a parameter because it belongs
     *           to whatever owns the box, not to the font.
     *  @param text text to draw
     *  @param alignment where to place it within the box
     *  @param x left edge of the box
     *  @param y top edge of the box
     *  @param width width of the box
     *  @param height height of the box
     *  @see Alignment::GetAlignedXY
     */
    void DrawAligned(const std::string& text, const Alignment& alignment,
                     float x, float y, float width, float height) const;
    /**
     *  @overload
     *  @param text text to draw
     *  @param alignment where to place it within the box
     *  @param x left edge of the box
     *  @param y top edge of the box
     *  @param width width of the box
     *  @param height height of the box
     *  @param tint colour to use instead of this font's colour
     */
    void DrawAligned(const std::string& text, const Alignment& alignment,
                     float x, float y, float width, float height,
                     Color tint) const;

    /**
     *  @brief Measures text with this font.
     *  @details Wrapper over MeasureTextEx. Returns {0, 0} before InitWindow.
     *  @param text text to measure
     *  @returns Width and line box height in pixels.
     *  @see raylib's %MeasureTextEx
     */
    Vector2 MeasureText(const std::string& text) const;
    /**
     *  @brief Measures the width of the text.
     *  @param text text to measure
     *  @returns Width in pixels.
     *  @see MeasureText
     */
    float MeasureTextWidth(const std::string& text) const;
    /**
     *  @brief Measures the line box height of the text.
     *  @details Equals font size for single line text, and grows by
     *           fontSize + lineSpacing per newline.
     *  @param text text to measure
     *  @returns Height in pixels.
     */
    float MeasureTextHeight(const std::string& text) const;

    /**
     *  @brief Gets the height of the visible text.
     *  @details Cap height for a single line; each further line adds a line box.
     *  @param text text to measure
     *  @returns Ink height in pixels.
     */
    float GetInkHeight(const std::string& text) const;
    /**
     *  @brief Gets the visible size of the text.
     *  @details Width as measured, height from GetInkHeight rather than the
     *           line box, so alignment centres what a reader actually sees.
     *  @param text text to measure
     *  @returns Ink width and height in pixels.
     */
    Vector2 GetInkSize(const std::string& text) const;

    /**
     *  @brief Gets the ink height of a capital letter.
     *  @details Unlike font size, this is what a reader actually sees. Font
     *           size is the em box, which includes empty descender space.
     *           Returns 0 before InitWindow.
     *  @returns Height of 'H' in pixels at the current font size.
     */
    float GetCapHeight() const;
    /**
     *  @brief Gets the distance from the top of the line box down to the top
     *         of a capital letter.
     *  @returns Distance in pixels at the current font size, 0 before InitWindow.
     */
    float GetCapOffset() const;
    /**
     *  @brief Gets the y offset that optically centres one line of text.
     *  @details Centres the visible ink rather than the line box, so text does
     *           not sit high once a real font is loaded. Use it as
     *           font.DrawText(t, x, yAnchor + font.GetVerticalCentreOffset(height)).
     *  @param boxHeight height of the box to centre within
     *  @returns Offset from the top of the box.
     */
    float GetVerticalCentreOffset(float boxHeight) const;

    /**
     *  @brief Cuts text to fit a width, ending it with an ellipsis.
     *  @details Keeps whole codepoints, so multi-byte characters are never
     *           split. Measures the same way as MeasureText, in one pass.
     *  @param text text to cut
     *  @param maxWidth width to fit into
     *  @returns The text unchanged if it fits, otherwise the longest start of
     *           it that fits with "..." after it. Just "..." if nothing does.
     */
    std::string Truncate(const std::string& text, float maxWidth) const;

    /**
     *  @brief Gets the current layout key.
     *  @returns key of this font as it is now
     *  @see LayoutKey
     */
    LayoutKey GetLayoutKey() const;

    /// True when this font can actually be measured and drawn.
    static bool IsDrawable(const ::Font& f);

    /**
     *  @brief Appends a Unicode codepoint to a UTF-8 string.
     *  @details Wrapper over raylib's CodepointToUTF8. Use this instead of casting
     *           to char - a cast truncates anything above U+007F, so 'ż' becomes
     *           '|'.
     *  @param text string to append to
     *  @param codepoint Unicode codepoint, e.g. as returned by GetCharPressed
     *  @see raylib's %CodepointToUTF8
     */
    static void AppendCodepoint(std::string& text, int codepoint);

    /**
     *  @brief Removes the last whole character from a UTF-8 string.
     *  @details Strips continuation bytes before the lead byte, so one call removes
     *           one visible character rather than one byte. Safe on empty strings.
     *  @param text string to remove from
     */
    static void PopBackCodepoint(std::string& text);

    void GetProperties(std::vector<Property*>& out) override; ///< Property's, plus colour

    /**
     *  @brief Same settings, colour and loaded font.
     *  @details Fonts loaded from the same path are equal even with separate atlases. Borrowed fonts
     *           (SetFont) are equal if they share the atlas. Which missing glyphs were warned about doesn't count.
     */
    bool operator==(const Font& other) const;

private:
    std::shared_ptr<::Font> font;         ///< atlas; null means use the default font
    std::string filePath;                 ///< path stored for LoadFont
    float fontSize = 20.0f;               ///< em size; numerator of fontSize / baseSize
    float spacing = -1.0f;                ///< horizontal gap; negative means automatic
    float lineSpacing = 0.0f;             ///< extra vertical gap between lines
    int loadSize = 0;                     ///< atlas rasterisation size; 0 means match fontSize
    std::vector<int> codepoints;          ///< charset baked into the atlas
    mutable std::set<int> warnedCodepoints; ///< deduplicates missing glyph warnings
    std::string loadedFrom;               ///< path the current atlas came from; empty if borrowed
    unsigned long long atlasID = 0;       ///< unique per loaded or borrowed atlas, 0 for the default font

    /**
     *  @brief Gets the font to actually draw with.
     *  @returns The loaded atlas, or raylib's default font.
     */
    ::Font Resolve() const;
    /**
     *  @brief Gets the ratio the atlas is scaled by when drawing.
     *  @returns fontSize / baseSize.
     */
    float GetScaleFactor() const;
    /**
     *  @brief Pushes line spacing into raylib's global text state.
     *  @details SetTextLineSpacing is global, so it is set before every draw
     *           and measure rather than assumed.
     */
    void ApplyLineSpacing() const;
    /**
     *  @brief Reloads the atlas if this Font owns one loaded from a path.
     */
    void ReloadIfLoaded();

    /**
     *  @brief Appends the codepoints of a preset to a vector.
     */
    static void AppendPreset(std::vector<int>& target, Charset preset);
    /**
     *  @brief Adds ASCII, then sorts and deduplicates.
     */
    static void NormaliseCharset(std::vector<int>& target);

    /**
     *  @brief Gets a glyph index that is safe to use on recs and glyphs.
     *  @returns Index, or -1 when there is nothing to index into.
     */
    static int SafeGlyphIndex(const ::Font& f, int codepoint);
    /**
     *  @brief Gets a new atlas ID, never given out before.
     */
    static unsigned long long NextAtlasID();
};

/**
 *  @brief Non-default font
 *  @details Holds either a Font or nothing. When unset, the widget's default
 *           font applies. Only methods that supply a font (SetFont, SetFilePath,
 *           LoadFont(fileName)) set it. IsOverridden, ClearOverride, GetOr and
 *           operator== work either way. Everything else throws std::logic_error
 *           when no font is set - check IsOverridden() first.
 *  @see CPPFX::Font
 */
class OverrideFont : public Property {
public:
    /**
     *  @brief Default constructor. Starts unset.
     */
    explicit OverrideFont(Item* owner = nullptr, const std::string& ID = "") : Property("OverrideFont", owner, ID) {}
    OverrideFont(const OverrideFont&) = default; ///< copies the font, without an owner
    OverrideFont& operator=(const OverrideFont& other); ///< copies the font, keeping its own ID and owner

    /**
     *  @brief Checks whether a font is set.
     *  @return true if a font is set, false otherwise.
     */
    bool IsOverridden() const;
    /**
     *  @brief Gets a copy of the overriding font.
     *  @return The font. Shares the atlas with the override.
     *  @throws std::logic_error if no font is set
     */
    CPPFX::Font GetOverride() const;
    /**
     *  @brief Removes the font, making the override unset.
     */
    void ClearOverride();
    /// The overriding font if set, otherwise the fallback.
    const CPPFX::Font& GetOr(const CPPFX::Font& fallback) const;

    /**
     *  @brief Sets the overriding font.
     *  @param font font to use instead of the default one
     */
    void SetFont(const Font& font);

    /// @name Forwarded to Font
    /// Each behaves as the Font method of the same name.
    /// @throws std::logic_error if no font is set, except SetFont, SetFilePath and LoadFont, which don't need one
    ///@{
    void SetFilePath(const std::string& path);
    const std::string& GetFilePath() const;
    void ClearFilePath();

    void LoadFont();
    void LoadFont(const std::string& fileName);
    void UnloadFont();
    const std::string& GetLoadedPath() const;

    bool IsFontValid() const;
    bool IsDefaultFont() const;
    long GetShareCount() const;

    void SetFont(const ::Font& font);
    ::Font GetFont() const;
    void ClearFont();

    void SetFontSize(float size);
    float GetFontSize() const;

    void SetLoadSize(int size);
    int GetLoadSize() const;
    int GetBaseSize() const;

    void SetSpacing(float spacing);
    float GetSpacing() const;
    void SetAutoSpacing();
    bool IsAutoSpacing() const;

    void SetLineSpacing(float spacing);
    float GetLineSpacing() const;

    void SetCharset(Font::Charset preset);
    void SetCharset(const std::string& sampleText);
    void SetCharset(const std::vector<int>& codepoints);
    void AddCharset(Font::Charset preset);
    void AddCharset(const std::string& sampleText);
    std::vector<int> GetCharset() const;
    void ClearCharset();

    bool HasGlyph(int codepoint) const;
    std::vector<int> FindMissingGlyphs(const std::string& text) const;
    bool CanRender(const std::string& text) const;
    std::vector<int> ValidateCharset() const;
    void WarnAboutMissingGlyphs(const std::string& text,
                                const std::string& context = "") const;

    void DrawText(const std::string& text, float x, float y) const;
    void DrawText(const std::string& text, Vector2 position) const;
    void DrawText(const std::string& text, float x, float y, Color tint) const;
    void DrawTextPro(const std::string& text, Vector2 position,
                     Vector2 origin, float rotation) const;

    void DrawTextAt(const std::string& text, Vector2 inkTopLeft) const;
    void DrawTextAt(const std::string& text, Vector2 inkTopLeft,
                    Color tint) const;

    void DrawAligned(const std::string& text, const Alignment& alignment,
                     float x, float y, float width, float height) const;
    void DrawAligned(const std::string& text, const Alignment& alignment,
                     float x, float y, float width, float height,
                     Color tint) const;

    Vector2 MeasureText(const std::string& text) const;
    float MeasureTextWidth(const std::string& text) const;
    float MeasureTextHeight(const std::string& text) const;

    float GetInkHeight(const std::string& text) const;
    Vector2 GetInkSize(const std::string& text) const;

    float GetCapHeight() const;
    float GetCapOffset() const;
    float GetVerticalCentreOffset(float boxHeight) const;

    std::string Truncate(const std::string& text, float maxWidth) const;
    ///@}

    bool operator==(const OverrideFont& other) const; ///< both unset, or both set to equal fonts

private:
    std::optional<Font> font = std::nullopt; ///< empty means unset

    Font& Checked(const char* func); ///< the font; throws std::logic_error naming func if unset
    const Font& Checked(const char* func) const; ///< the font; throws std::logic_error naming func if unset
};

}

#endif // CPPFX_FONT_H
