#ifndef PROPERTIES_H
#define PROPERTIES_H

#include <functional> // for function
#include <iostream>   // for operator<<, basic_ostream, char_traits, cerr
#include <stdexcept>  // for invalid_argument
#include <string>     // for string, allocator
#include <raylib.h>   // for Color, BLACK, LIGHTGRAY, DARKGRAY, GRAY
#include <memory>     // for shared_ptr
#include <vector>     // for vector
#include <set>        // for set
#include <optional>   // for optional

/**
 *  @file
 *  @brief Contains properties composed into widgets and some helpers.
 *  @details Colour, Font and their Override versions, Border, Alignment and NestedProperty. Also British spelling hacks and THROW and WARN macros.
 */

/**
 *  @name Colour hacks
 *  @brief Hacky macros to make British spelling work
 *  @details raylib uses American spelling (e.g GRAY), but British English uses a different one (e.g GREY).
 *  These simple macros map British spelling to the American one for seamless use anywhere.
 *  For parity, Colour methods return the original raylib spellings, even if British are handled in input.
 *  @{
 */
#define GREY GRAY
#define DARKGREY DARKGRAY
#define LIGHTGREY LIGHTGRAY
/** @} */

/**
 *  @def CPPFX_WARN(msg)
 *  @brief Prints a warning to std::cerr, prefixed with "[CPPFX Warning]".
 *  @details Debug builds only; compiles to nothing under NDEBUG.
 *  @param msg streamed into std::cerr, so it can be a << chain
 */
#ifdef NDEBUG
#define CPPFX_WARN(msg) ((void)0)
#else
#define CPPFX_WARN(msg) std::cerr << "[CPPFX Warning] " << msg << "\n"
#endif

/**
 *  @brief Throws an exception within a widget.
 *  @details Creates an error message from widget type and widget ID.
 *           Needs fxID and ID in scope, so only works inside Item's member functions.
 *  @param ex exception type
 *  @param msg exception message
 */
#define CPPFX_THROW(ex, msg) throw ex(std::string("In ") + (this->fxID) + " " + (this->ID) + ": " + (msg))
/**
 *  @brief Throws an exception outside a widget.
 *  @details Creates an error message from given widget type and widget ID. Manual version of CPPFX_THROW for standardisation of exceptions. Used in properties.
 *  @param ex exception type
 *  @param fxID widget type
 *  @param ID widget ID
 *  @param msg exception message
 *  @see CPPFX_THROW
 */
#define CPPFX_THROW_NO_ITEM(ex, fxID, ID, msg) throw ex(std::string("In ") + (fxID) + " " + (ID) + ": " + (msg))

namespace CPPFX {

class Item; // declaration for NestedProperty

/**
 *  @class Colour
 *  @brief Wrapper over raylib colours.
 *  @details Used in every widget and property. Accepts named raylib colours
 *           and custom literals in the form #RRGGBBAA (hex) or #RRRGGGBBBAAA (dec).
 *           Labelled forms #RrrGggBbbAaa (hex) and #RrrrGgggBbbbAaaa (dec) are
 *           accepted too. Alpha is optional and defaults to opaque.
 */
class Colour {
public:

    /**
     *  @brief Default constructor.
     *  @details Sets colour as light grey.
     */
    Colour() : value(LIGHTGRAY) {}
    /**
     *  @brief Constructor for setting the colour by name or literal.
     *  @param colour name of the colour, or a custom literal.
     *  @details Ignores capitalisation. GetColourString reports the canonical
     *           name, so Colour("grey") reports "GRAY".
     *  @throws std::invalid_argument if the input is empty or the literal is malformed
     *  @throws std::out_of_range if the name isn't a known colour
     */
    explicit Colour(const std::string& colour) : value(StringToColour(Normalise(colour))) {}
    /**
     *  @brief Constructor for setting colour by value.
     *  @param colour value of the colour.
     */
    Colour(Color colour) : value(colour) {}

    /**
     *  @brief Sets colour using its name or a custom literal.
     *  @param colour colour's name, or #RRGGBBAA / #RRRGGGBBBAAA, or labelled #RrrGggBbbAaa / #RrrrGgggBbbbAaaa. Alpha is optional. E.g #123456, #12345678, #012034056, #012034056078 or #R12G34B56
     *  @details Ignores capitalisation. Both GRAY and GREY work.
     *  @throws std::invalid_argument if the input is empty or the literal is malformed
     *  @throws std::out_of_range if the name isn't a known colour
     */
    void SetColour(const std::string& colour);
    /**
     *  @brief Sets colour using its value.
     *  @param colour colour's value - {R, G, B, A} or Raylib's defines.
     */
    void SetColour(Color colour);

    /**
     *  @brief Gets colour name.
     *  @details Returns the canonical raylib spelling for known colours -
     *           never the British aliases. Custom colours come back as literals.
     *  @return A string that's the colour's name.
     */
    std::string GetColourString() const;
    /**
     *  @brief Gets colour.
     *  @return Raylib's colour value.
     */
    Color GetColour() const;

    /**
     *  @brief Sets custom colour literals to be reported in hexadecimal.
     *  @details Affects GetColourString only, and only for colours with no
     *           name - #1E90FF rather than #030144255. Both forms are
     *           always accepted on input.
     *  @see SetLiteralBase
     */
    void SetHex();
    /**
     *  @brief Sets custom colour literals to be reported in decimal.
     *  @details Affects GetColourString only, and only for colours with no
     *           name - #030144255 rather than #1E90FF. Both forms are
     *           always accepted on input.
     *  @see SetLiteralBase
     */
    void SetDec();
    /**
     *  @brief Sets the base used when reporting custom colour literals.
     *  @param hex true for hexadecimal, false for decimal.
     *  @details Convenience for the two previous methods, for when the base
     *           is held in a variable.
     *  @see SetHex
     *  @see SetDec
     */
    void SetLiteralBase(bool hex);
    /**
     *  @brief Checks which base custom colour literals are reported in.
     *  @returns true if hexadecimal, false if decimal.
     */
    bool IsHex() const;

    /**
     *  @brief Compares two colours by value.
     *  @param other the colour to compare against
     *  @returns true if RGBA match
     *  @details Only RGBA is compared - a colour built from "GRAY" equals one
     *           built from "#828282", and the literal base is ignored.
     */
    bool operator==(const Colour& other) const;
    /**
     *  @brief Negation of operator==.
     */
    bool operator!=(const Colour& other) const;

    operator Color() const { return value; }

    /**
     *  @brief Reduces this colour's opacity.
     *  @param factor 0.0 fully transparent, 1.0 unchanged
     *  @details Clamps factor. Only alpha is changed.
     */
    void FadeTo(float factor);
    /**
     *  @brief Reduces given colour's opacity.
     *  @param colour colour to fade
     *  @param factor 0.0 fully transparent, 1.0 unchanged
     *  @returns The faded colour.
     *  @details Clamps factor. Only alpha is changed.
     */
    static Color Fade(Color colour, float factor);
    /**
     *  @overload
     */
    static Colour Fade(const Colour& colour, float factor);

    /**
     *  @brief Blends this colour towards another.
     *  @param target colour to blend towards
     *  @param factor 0.0 leaves the colour unchanged, 1.0 makes it the target
     *  @details Clamps factor. Blends all four channels, alpha included.
     */
    void BlendTo(Color target, float factor);
    /**
     *  @overload
     */
    void BlendTo(const Colour& target, float factor);
    /**
     *  @brief Blends given colour towards another.
     *  @param colour starting colour
     *  @param target colour to blend towards
     *  @param factor 0.0 leaves the colour unchanged, 1.0 makes it the target
     *  @returns The blended colour.
     *  @details Clamps factor. Blends all four channels, alpha included.
     */
    static Color Blend(Color colour, Color target, float factor);
    /**
     *  @overload
     */
    static Colour Blend(const Colour& colour, const Colour& target, float factor);

    /**
     *  @brief Linearly interpolates one of this colour's channels towards a target value.
     *  @param channel channel to modify {'r', 'g', 'b', 'a'}, case-insensitive
     *  @param target value to interpolate towards
     *  @param factor 0.0 leaves the channel unchanged, 1.0 makes it the target
     *  @details Clamps factor. The result is rounded.
     *  @throws std::invalid_argument if channel isn't one of r, g, b, a
     */
    void LerpTo(char channel, unsigned char target, float factor);
    /**
     *  @brief Linearly interpolates a single channel value towards a target.
     *  @param value starting value
     *  @param target value to interpolate towards
     *  @param factor 0.0 returns value, 1.0 returns target
     *  @details Clamps factor.
     *  @returns The interpolated value, rounded.
     */
    static unsigned char Lerp(unsigned char value, unsigned char target, float factor);

    static Color SetGreen(unsigned char value, Color colour);
    void SetGreen(unsigned char value);
    static Color SetRed(unsigned char value, Color colour);
    void SetRed(unsigned char value);
    static Color SetBlue(unsigned char value, Color colour);
    void SetBlue(unsigned char value);
    static Color SetAlpha(unsigned char value, Color colour);
    void SetAlpha(unsigned char value);

private:
    Color value;        ///< Raylib's colour
    bool hex = false;   ///< whether custom literals are reported in hex or dec

    /// How the literal is laid out: digits per channel, and how many channels.
    struct ColourLayout;

    /**
     *  @brief Gets a colour value from a name or custom literal.
     *  @param str A colour's name, or a hex/dec literal.
     *  @returns colour's value {R, G, B, A}
     *  @throws std::invalid_argument if str is empty or the literal is malformed
     *  @throws std::out_of_range if the name isn't a known colour
     */
    static Color StringToColour(const std::string& str);
    /**
     *  @brief Gets the name of a colour from its value.
     *  @details Falls back to a custom literal when the value isn't a known colour.
     *  @param c color value
     *  @returns canonical name, or a literal
     */
    std::string ColourToString(Color c) const;
    /// Normalises a potential colour name for further validity check.
    static std::string Normalise(const std::string& str);
    static ColourLayout DetectLayout(const std::string& s);
    static Color ParseLiteral(const std::string& s);
};

/**
 *  @brief Optional colour override.
 *  @details Holds either a Colour or nothing. When unset, the widget's default
 *           colour applies. Every method other than SetColour, GetColourString,
 *           IsOverridden, ClearOverride and the comparison operators throws
 *           std::logic_error when no colour is set - check IsOverridden() first.
 *  @see CPPFX::Colour
 */
class OverrideColour {
public:
    OverrideColour() {}

    /**
     *  @brief Sets colour using its name or a custom literal.
     *  @param colour colour's name, or #RrrGggBbb[Aaa] / #RrrrGgggBbbb[Aaaa]
     *  @details Ignores capitalisation. Both GRAY and GREY work.
     *  @throws std::invalid_argument if the input is empty or the literal is malformed
     *  @throws std::out_of_range if the name isn't a known colour
     */
    void SetColour(const std::string& colour);
    /**
     *  @brief Sets colour using its value.
     *  @param colour colour's value - {R, G, B, A} or Raylib's defines.
     */
    void SetColour(Color colour);

    /**
     *  @brief Gets colour name.
     *  @details Returns the canonical raylib spelling for known colours -
     *           never the British aliases. Custom colours come back as literals.
     *  @return The colour's name or literal, or "NONE" if no colour is set.
     */
    std::string GetColourString() const;
    /**
     *  @brief Gets colour.
     *  @return Raylib's colour value.
     *  @throws std::logic_error if no colour is set
     */
    Color GetColour() const;

    /**
     *  @brief Sets custom colour literals to be reported in hexadecimal.
     *  @details Affects GetColourString only, and only for colours with no
     *           name - #R1EG90BFF rather than #R030G144B255. Both forms are
     *           always accepted on input.
     *  @throws std::logic_error if no colour is set
     *  @see SetLiteralBase
     */
    void SetHex();
    /**
     *  @brief Sets custom colour literals to be reported in decimal.
     *  @details Affects GetColourString only, and only for colours with no
     *           name - #R030G144B255 rather than #R1EG90BFF. Both forms are
     *           always accepted on input.
     *  @throws std::logic_error if no colour is set
     *  @see SetLiteralBase
     */
    void SetDec();
    /**
     *  @brief Sets the base used when reporting custom colour literals.
     *  @param hex true for hexadecimal, false for decimal.
     *  @details Convenience for the two previous methods, for when the base
     *           is held in a variable.
     *  @throws std::logic_error if no colour is set
     *  @see SetHex
     *  @see SetDec
     */
    void SetLiteralBase(bool hex);
    /**
     *  @brief Checks which base custom colour literals are reported in.
     *  @return true if hexadecimal, false if decimal.
     *  @throws std::logic_error if no colour is set
     */
    bool IsHex() const;

    /**
     *  @brief Compares two overrides by value.
     *  @param other the override to compare against
     *  @return true if both are unset, or both are set and RGBA match.
     *          false if only one is set.
     *  @details Names are ignored - a colour built from "GRAY" equals one
     *           built from "#R82G82B82".
     */
    bool operator==(const OverrideColour& other) const;
    /**
     *  @brief Negation of operator==.
     */
    bool operator!=(const OverrideColour& other) const;

    /**
     *  @brief Reduces the colour's opacity.
     *  @param factor 0.0 fully transparent, 1.0 unchanged
     *  @details Clamps the factor.
     *  @throws std::logic_error if no colour is set
     */
    void FadeTo(float factor);

    /**
     *  @brief Blends this colour towards another.
     *  @param target colour to blend towards
     *  @param t 0.0 leaves the colour unchanged, 1.0 makes it the target
     *  @details Clamps t. Blends all four channels, alpha included.
     *  @throws std::logic_error if no colour is set
     */
    void BlendTo(Color target, float t);
    /**
     *  @overload
     */
    void BlendTo(const Colour& target, float t);
    /**
     *  @brief Linearly interpolates a single channel from a to b.
     *  @param channel channel to modify {'r', 'g', 'b'}
     *  @param b target value
     *  @param t must be within [0, 1] - not clamped, unlike Blend
     *  @returns The interpolated channel, rounded.
     */
    void LerpTo(char channel, unsigned char b, float t);

    /**
     *  @brief Checks whether a colour is set.
     *  @return true if a colour is set, false otherwise.
     */
    bool IsOverridden() const;
    /**
     *  @brief Gets a copy of the overriding colour.
     *  @return The colour.
     *  @throws std::logic_error if no colour is set
     */
    Colour GetOverride() const;
    /**
     *  @brief Removes the colour, making the override unset.
     */
    void ClearOverride();

private:
    std::optional<Colour> colour = std::nullopt;

    Colour& Checked(const char* func);
    const Colour& Checked(const char* func) const;
};

/**
 *  @class Property
 *  @brief Base for other properties.
 *  @details Holds the property's colour and its name.
 */
class Property {
public:
    Colour colour;

    explicit Property(const std::string& i) : fxID(i) {}
    Property(const std::string& i, Color colour) : colour(colour), fxID(i)  {}
    Property(const std::string& i, const std::string& colour) : colour(colour), fxID(i) {}

    virtual ~Property() = default;

    /**
     *  @brief Returns name of the property.
     *  @returns Name of the property.
     */
    const std::string& GetFxID() const;

protected:
    std::string fxID; ///< internal use ID

};

/**
 *  @class Border
 *  @brief The outline around an item.
 *  @details Draws outside the item, thickness radiating outwards, rather than into the item by default. Allows overriding default behaviour by a lambda.
 */
class Border : public Property {
public:

    /**
     *  @brief Default constructor.
     *  @details Sets colour to black and thickness to 0, turning off border by default in all items.
     */
    Border() : Property("Border", BLACK), thickness(0), drawMyself(nullptr) {}

    /**
     * @brief Sets the thickness value.
     * @param thickness new thickness value.
     * @throws std::invalid_argument If thickness is negative.
     */
    void SetThickness(float thickness);
    /**
     *  @brief Gets thickness.
     *  @returns thickness value.
     */
    float GetThickness() const;

    /**
     *  @brief Sets drawing method to one specified.
     *  @param drawMyself how the border should draw itself around an item. Takes in the border itself
     *         (for thickness and colour), and item's top-left corner and dimensions.
     *  @note Only called when thickness is greater than 0, so set the thickness too.
     */
    void SetDrawingMethod(const std::function<void(const Border& border, float x, float y, float width, float height)>& drawMyself);
    /**
     *  @brief Sets custom drawing method to null.
     *  @details Goes back to default drawing method.
     *  @see Border::DrawMyself for default drawing method.
     */
    void RemoveDrawingMethod();

    /**
     *  @brief Draws border around an item.
     *  @details Default border draws around and outwards an item, i.e. x - thickness is the end point of border. Draws only when thickness is greater than 0.
     *  @param x item's x coordinate
     *  @param y item's y coordinate
     *  @param width item's width
     *  @param height item's height
     */
    void DrawMyself(float x, float y, float width, float height) const;

private:
    float thickness; ///< thickness of the border, radiating outward
    std::function<void(const Border& border, float x, float y, float width, float height)> drawMyself; ///< drawing method
};

/**
 *  @class Alignment
 *  @brief 3 x 3 alignment grid for text display or containers arrangement.
 */
class Alignment : public Property {
public:
    enum Alignments {
        TOP_LEFT,       TOP_CENTRE,     TOP_RIGHT,
        CENTRE_LEFT,    CENTRE,         CENTRE_RIGHT,
        BOTTOM_LEFT,    BOTTOM_CENTRE,  BOTTOM_RIGHT,
        //aliases (convenience and reuse of axes)
        LEFT = CENTRE_LEFT,
        RIGHT = CENTRE_RIGHT,
        TOP = TOP_CENTRE,
        UP = TOP_CENTRE,
        ABOVE = TOP_CENTRE,
        BOTTOM = BOTTOM_CENTRE,
        DOWN = BOTTOM_CENTRE,
        UNDER = BOTTOM_CENTRE,
        MIDDLE = CENTRE,
        TOP_CENTER = TOP_CENTRE,
        CENTER_LEFT = CENTRE_LEFT,
        CENTER = CENTRE,
        BOTTOM_CENTER = BOTTOM_CENTRE,
        CENTER_RIGHT = CENTRE_RIGHT
    }; ///< alignments matrix

    /**
     *  @brief Default constructor
     *  @details Sets alignment to top left.
     */
    Alignment() : Property("Alignment"), alignment(TOP_LEFT) {}
    /**
     *  @brief Constructor for setting alignment using enum value.
     */
    Alignment(const Alignments& a) : Property("Alignment"), alignment(a) {}
    /**
     *  @brief Constructor for setting alignment using string.
     *  @throws std::invalid_argument if the string is not a known alignment
     *  @see StringToAlignment
     */
    Alignment(const std::string& a) : Property("Alignment"), alignment(StringToAlignment(a)) {}
    /**
     *  @overload
     */
    Alignment(const char* a) : Property("Alignment"), alignment(StringToAlignment(a)) {}

    /**
     *  @brief Sets the alignment based on a string.
     *  @details Normalises by toupper only.
     *  @param alignment string of the alignment
     *  @throws std::invalid_argument if the parameter is not in the Alignments enum
     */
    void SetAlignment(const std::string& alignment);
    /**
     *  @brief Sets the alignment based on the value.
     *  @param alignment value to be set
     */
    void SetAlignment(const Alignments& alignment);
    /**
     *  @brief Gets the current alignment as a value
     *  @returns An enum value corresponding to the current alignment.
     */
    Alignments GetAlignment() const;
    /**
     *  @brief Gets the current alignment as a string.
     *  @returns A string corresponding to the current alignment.
     */
    std::string GetAlignmentString() const;

    /**
     *  @brief Checks whether the current alignment is X_RIGHT.
     *  @returns true if right
     */
    bool IsRightAlignment() const;
    /**
     *  @brief Checks whether the current alignment is X_LEFT.
     *  @returns true if left
     */
    bool IsLeftAlignment() const;
    /**
     *  @brief Checks whether the current alignment is X_CENTRE or CENTRE.
     *  @returns true if centre column
     */
    bool IsCentreColumnAlignment() const;
    /**
     *  @brief Checks whether the current alignment is CENTRE_X or CENTRE.
     *  @returns true if centre row
     */
    bool IsCentreRowAlignment() const;
    /**
     *  @brief Checks whether the current alignment is BOTTOM_X.
     *  @returns true if bottom
     */
    bool IsBottomAlignment() const;
    /**
     *  @brief Checks whether the current alignment is TOP_X.
     *  @returns true if top
     */
    bool IsTopAlignment() const;

    /**
     *  @brief Gets x coordinate aligned according to current alignment.
     *  @details Left-column alignments return boxX unchanged.
     *  @param boxX x coordinate of the box
     *  @param contentWidth width of the object to align, for properly centring it
     *  @param boxWidth width of the space in which aligning is happening
     *  @returns content's x aligned to the current alignment
     *  @throws std::invalid_argument if contentWidth or boxWidth is negative
     */
    float GetAlignedX(float boxX, float contentWidth, float boxWidth) const;
    /**
     *  @brief Gets y coordinate aligned according to current alignment.
     *  @details Top-row alignments return boxY unchanged.
     *  @param boxY y coordinate of the box
     *  @param contentHeight height of the object to align, for properly centring it
     *  @param boxHeight height of the space in which aligning is happening
     *  @returns content's y aligned to the current alignment
     *  @throws std::invalid_argument if contentHeight or boxHeight is negative
     */
    float GetAlignedY(float boxY, float contentHeight, float boxHeight) const;

    /**
     *  @brief Places content within a box according to this alignment.
     *  @param boxX left edge of the box
     *  @param boxY top edge of the box
     *  @param boxWidth width of the box
     *  @param boxHeight height of the box
     *  @param contentWidth width of the thing being placed
     *  @param contentHeight height of the thing being placed
     *  @returns Top-left corner for the content.
     *  @throws std::invalid_argument if any width or height is negative
     */
    Vector2 GetAlignedXY(float boxX, float boxY, float boxWidth, float boxHeight,
                         float contentWidth, float contentHeight) const;

    /**
     *  @brief Gets alignment's name based on value.
     *  @details Returns only the 9 base values.
     *  @param alignment alignment value
     *  @returns string with the alignment's name
     *  @throws std::invalid_argument if the value is outside the enum
     */
    static std::string AlignmentToString(const Alignments& alignment);
    /**
     *  @brief Gets alignment based on a name.
     *  @details Ignores capitalisation. Accepts aliases and returns the base value they map to.
     *  @param alignment name of the alignment
     *  @returns Alignment
     *  @throws std::invalid_argument if the name is not a known alignment
     */
    static Alignments StringToAlignment(const std::string& alignment);

private:
    Alignments alignment; ///< current alignment
};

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
 *  @see ::DrawTextEx
 */
class Font : public Property {
public:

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
     *  @brief Default constructor.
     *  @details Sets font's size to 20, colour to black and charset to
     *           LATIN_EXTENDED. Does not touch the GPU, so it is safe to
     *           construct before InitWindow.
     */
    Font() : Property("Font", BLACK), fontSize(20.0f), spacing(-1.0f), lineSpacing(0.0f), loadSize(0) {
        AppendPreset(codepoints, Charset::LATIN_EXTENDED);
        NormaliseCharset(codepoints);
    }

    /**
     *  @brief Constructor for custom size.
     *  @param fS size of the font to be set.
     *  @throws std::invalid_argument if the size is negative.
     *  @note Prints a warning if size is 0.
     */
    explicit Font(float fS) : Font() {
        if (fS < 0.0f) {
            throw std::invalid_argument("In Font: Negative font size.");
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
     *  @see ::LoadFontEx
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
    float GetLineSpacing() const;

    /**
     *  @brief Sets the charset from a preset.
     *  @details Reloads the font if one is already loaded from a path.
     *  @param preset the preset to use
     */
    void SetCharset(Charset preset);
    /**
     *  @brief Adds a preset to the current charset.
     *  @details Reloads the font if one is already loaded from a path.
     */
    void AddCharset(Charset preset);
    /**
     *  @brief Sets the charset from a sample of text.
     *  @details Every distinct character in the sample is baked into the atlas,
     *           on top of ASCII. Reloads the font if one is already loaded from
     *           a path. E.g SetCharset("ĄąĆćĘęŁłŃńÓóŚśŹźŻż").
     *  @param sampleText text containing the characters that must be renderable
     *  @throws std::invalid_argument if sampleText is empty
     *  @see ::LoadCodepoints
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
     *  @brief Adds a sample of text to the current charset.
     *  @details Reloads the font if one is already loaded from a path.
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
     *  @see ::DrawTextEx
     */
    void DrawText(const std::string& text, float x, float y) const;
    /**
     *  @overload
     */
    void DrawText(const std::string& text, Vector2 position) const;
    /**
     *  @overload
     *  @param tint colour to use instead of this font's colour
     */
    void DrawText(const std::string& text, float x, float y, Color tint) const;
    /**
     *  @brief Draws rotated text.
     *  @details Uses this font's colour.
     *  @param text text to draw
     *  @param position top-left of the line box
     *  @param origin rotation origin, relative to position
     *  @param rotation rotation in degrees
     *  @see ::DrawTextPro
     */
    void DrawTextPro(const std::string& text, Vector2 position,
                     Vector2 origin, float rotation) const;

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
     *  @param tint colour to use instead of this font's colour
     */
    void DrawTextAt(const std::string& text, Vector2 inkTopLeft,
                    Color tint) const;

    /**
     *  @brief Measures text with this font.
     *  @details Wrapper over MeasureTextEx. Returns {0, 0} before InitWindow.
     *  @param text text to measure
     *  @returns Width and line box height in pixels.
     *  @see ::MeasureTextEx
     */
    Vector2 MeasureText(const std::string& text) const;
    /**
     *  @brief Measures the width of the text.
     *  @see MeasureText
     */
    float MeasureTextWidth(const std::string& text) const;
    /**
     *  @brief Measures the line box height of the text.
     *  @details Equals font size for single line text, and grows by
     *           fontSize + lineSpacing per newline.
     */
    float MeasureTextHeight(const std::string& text) const;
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
     *  @brief Appends a Unicode codepoint to a UTF-8 string.
     *  @details Wrapper over raylib's CodepointToUTF8. Use this instead of casting
     *           to char - a cast truncates anything above U+007F, so 'ż' becomes
     *           '|'.
     *  @param text string to append to
     *  @param codepoint Unicode codepoint, e.g. as returned by GetCharPressed
     *  @see ::CodepointToUTF8
     */
    static void AppendCodepoint(std::string& text, int codepoint);

    /**
     *  @brief Removes the last whole character from a UTF-8 string.
     *  @details Strips continuation bytes before the lead byte, so one call removes
     *           one visible character rather than one byte. Safe on empty strings.
     */
    static void PopBackCodepoint(std::string& text);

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
     *  @param tint colour to use instead of this font's colour
     */
    void DrawAligned(const std::string& text, const Alignment& alignment,
                     float x, float y, float width, float height,
                     Color tint) const;

    /// True when this font can actually be measured and drawn.
    static bool IsDrawable(const ::Font& f);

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
     *  @brief Gets the current layout key.
     *  @see LayoutKey
     */
    LayoutKey GetLayoutKey() const;

    /**
     *  @brief Gets the path the current atlas was loaded from.
     *  @details Empty when the default font is in use or the atlas was
     *           borrowed via SetFont. Unlike GetFilePath this reflects what
     *           is loaded, not what would load next.
     */
    const std::string& GetLoadedPath() const;

private:
    std::shared_ptr<::Font> font;         ///< atlas; null means use the default font
    std::string filePath;                 ///< path stored for LoadFont
    float fontSize;                       ///< em size; numerator of fontSize / baseSize
    float spacing;                        ///< horizontal gap; negative means automatic
    float lineSpacing;                    ///< extra vertical gap between lines
    int loadSize;                         ///< atlas rasterisation size; 0 means match fontSize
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
 *           font applies. Every method other than SetFont(const Font&),
 *           IsOverridden and ClearOverride throws std::logic_error when no
 *           font is set - check IsOverridden() first.
 *  @see CPPFX::Font
 */
class OverrideFont {
public:
    OverrideFont() {}

    /**
     *  @brief Sets the overriding font.
     *  @param font font to use instead of the default one
     */
    void SetFont(const Font& font);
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

    /// @name Forwarded to Font
    /// Each behaves as the Font method of the same name.
    /// @throws std::logic_error if no font is set
    ///@{
    void SetFilePath(const std::string& path);
    const std::string& GetFilePath() const;
    void ClearFilePath();

    void LoadFont();
    void LoadFont(const std::string& fileName);
    void UnloadFont();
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
    void AddCharset(Font::Charset preset);
    void SetCharset(const std::string& sampleText);
    void SetCharset(const std::vector<int>& codepoints);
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

    float GetInkHeight(const std::string& text) const;
    Vector2 GetInkSize(const std::string& text) const;
    void DrawTextAt(const std::string& text, Vector2 inkTopLeft) const;
    void DrawTextAt(const std::string& text, Vector2 inkTopLeft,
                    Color tint) const;

    Vector2 MeasureText(const std::string& text) const;
    float MeasureTextWidth(const std::string& text) const;
    float MeasureTextHeight(const std::string& text) const;
    std::string Truncate(const std::string& text, float maxWidth) const;

    float GetCapHeight() const;
    float GetCapOffset() const;
    float GetVerticalCentreOffset(float boxHeight) const;

    void DrawAligned(const std::string& text, const Alignment& alignment,
                     float x, float y, float width, float height) const;
    void DrawAligned(const std::string& text, const Alignment& alignment,
                     float x, float y, float width, float height,
                     Color tint) const;

    const std::string& GetLoadedPath() const;
    ///@}

private:
    std::optional<Font> font = std::nullopt;

    Font& Checked(const char* func);
    const Font& Checked(const char* func) const;
};

/**
 *  @brief Base for properties nested inside a widget.
 *  @details Keeps a pointer to the owning item, e.g. for error messages.
 */
struct NestedProperty {
    explicit NestedProperty(Item* o) : owner(o) {}

    NestedProperty(const NestedProperty&) = delete;
    NestedProperty& operator=(const NestedProperty&) { return *this; } ///< copies the settings, but keeps its own owner

protected:
    Item* owner; ///< item this property belongs to
};

/**
 * @class Callback
 * @brief Event handler
 * @details Arming and doing happen in the same frame, once. Arming an armed callback is a no-op. Callback handling is done by GUI.
 */
class Callback {
public:
    Callback() : armed(false), slot(nullptr), ID("Callback") {}
    Callback(const std::string& i) : armed(false), slot(nullptr), ID(i) {}

    /**
     *  @brief Arms the callback, preparing it for execution later.
     *  @details Does nothing if callback is not set.
     */
    void Arm();
    void Disarm(); ///< Disarms the callback
    /**
     *  @brief Checks whether the callback is armed.
     *  @returns true if armed
     */
    bool IsArmed() const;

    /**
     *  @brief Tries to execute callback
     *  @details Does nothing if it's not set or armed.
     */
    void Do();
    void Clear(); ///< Unsets the callback, leaving it empty
    /**
     *  @brief Sets the callback.
     *  @param func function that callback will call
     */
    void Set(const std::function<void()>& func);
    /**
     *  @brief Returns current callback
     *  @returns Function its calling.
     */
    std::function<void()> Get() const;
    /**
     *  @brief Checks whether callback's function is set
     *  @returns true if set
     */
    bool IsSet() const;

    void SetID(const std::string& ID);
    const std::string& GetID() const;

private:
    bool armed; ///< whether it should be called
    std::function<void()> slot; ///< what it will do
    std::string ID;

    void Execute(); ///< helper for calling, copies the function for safety
};

/**
 *  @class NumberFormat
 *  @brief Turns floats into text and back.
 *  @details Fixed number of decimals, with trailing zeros kept or trimmed.
 *           Ignores the locale, so the decimal point is always a dot.
 *           Usable without a widget through the static functions.
 */
class NumberFormat {
public:
    /**
     *  @brief What happens to zeros at the end of the decimals.
     *  @details KEEP - "3.00", "2.50"; TRIM_WHOLE - "3", "2.50"; TRIM - "3", "2.5".
     */
    enum TrailingZeros { KEEP, TRIM_WHOLE, TRIM };

    static constexpr int MAX_PRECISION = 9; ///< enough digits to tell any two floats apart

    /**
     *  @param precision number of decimals, 0 - 9
     *  @param zeros what happens to trailing zeros
     *  @throws std::out_of_range if precision is outside 0 - 9
     *  @note Prints a warning if precision is above 7.
     *  @see SetPrecision
     */
    explicit NumberFormat(int precision = 2, TrailingZeros zeros = TrailingZeros::TRIM_WHOLE);

    /**
     *  @brief Sets the number of decimals.
     *  @details A float holds about 7 significant digits, counting both sides of the point,
     *           so decimals past that are noise. Up to 9 is accepted, as 9 digits are enough
     *           to tell any two floats apart.
     *  @param digits 0 - 9
     *  @throws std::out_of_range if digits is outside 0 - 9
     *  @note Prints a warning if digits is above 7.
     */
    void SetPrecision(int digits);
    /**
     *  @returns number of decimals
     */
    int GetPrecision() const;
    /**
     *  @brief Sets what happens to trailing zeros.
     *  @param mode KEEP, TRIM_WHOLE or TRIM
     */
    void SetTrailingZeros(TrailingZeros mode);
    /**
     *  @returns current trailing zeros mode
     */
    TrailingZeros GetTrailingZeros() const;

    bool operator==(const NumberFormat&) const = default; ///< same precision and trailing zeros mode

    /**
     *  @brief Formats a value with this format's settings.
     *  @param value value to format
     *  @returns the value as text
     */
    std::string Format(float value) const;
    /**
     *  @brief Formats a fraction as a percentage with this format's settings.
     *  @details 0.425 at precision 1 gives "42.5%".
     *  @param fraction 1 is 100%
     *  @returns the percentage as text, with the % sign
     */
    std::string FormatPercentage(float fraction) const;

    /**
     *  @brief Formats a value.
     *  @details Rounds to the precision. A value that rounds to zero loses its minus sign.
     *  @param value value to format
     *  @param precision number of decimals, 0 - 9
     *  @param zeros what happens to trailing zeros
     *  @returns the value as text
     *  @throws std::out_of_range if precision is outside 0 - 9
     */
    static std::string Format(float value, int precision, TrailingZeros zeros);

    /**
     *  @brief Rounds a value to this format's precision.
     *  @param value value to round
     *  @returns the value as Format shows it, NaN and infinities unchanged
     */
    float Round(float value) const;
    /**
     *  @brief Rounds a value to a number of decimals.
     *  @param value value to round
     *  @param precision number of decimals, 0 - 9
     *  @returns the value as Format shows it, NaN and infinities unchanged
     *  @throws std::out_of_range if precision is outside 0 - 9
     */
    static float Round(float value, int precision);

private:
    int precision;               ///< number of decimals
    TrailingZeros trailingZeros; ///< what happens to trailing zeros

    static void CheckPrecision(int digits); ///< throws if digits is outside 0 - MAX_PRECISION
};

}
#endif // PROPERTIES_H
