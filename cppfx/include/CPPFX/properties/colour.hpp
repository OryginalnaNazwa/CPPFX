#ifndef CPPFX_COLOUR_H
#define CPPFX_COLOUR_H

#include <optional>  // for optional, nullopt
#include <string>    // for string
#include <raylib.h>

#include "property.hpp"

/**
 *  @file
 *  @brief Contains Colour and OverrideColour.
 */

namespace CPPFX {

/**
 *  @class Colour
 *  @brief Wrapper over raylib colours.
 *  @details Used in every widget and property. Accepts named raylib colours
 *           and custom literals in the form \#RRGGBBAA (hex) or \#RRRGGGBBBAAA (dec).
 *           Labelled forms \#RrrGggBbbAaa (hex) and \#RrrrGgggBbbbAaaa (dec) are
 *           accepted too. Alpha is optional and defaults to opaque.
 */
class Colour : public Property {
public:
    /**
     *  @brief Default constructor.
     *  @details Sets colour as light grey.
     */
    explicit Colour(Item* owner = nullptr, const std::string& ID = "") : Property("Colour", owner, ID) {}
    /**
     *  @brief Constructor for setting the colour by name or literal.
     *  @param colour name of the colour, or a custom literal.
     *  @details Ignores capitalisation. GetColourString reports the canonical
     *           name, so Colour("grey") reports "GRAY".
     *  @throws std::invalid_argument if the input is empty or the literal is malformed
     *  @throws std::out_of_range if the name isn't a known colour
     */
    explicit Colour(const std::string& colour) : Property("Colour"), value(StringToColour(Normalise(colour))) {}
    /**
     *  @brief Constructor for setting colour by value.
     *  @param colour value of the colour.
     */
    Colour(Color colour) : Property("Colour"), value(colour) {}

    /**
     *  @brief Sets colour using its name or a custom literal.
     *  @param colour colour's name, or \#RRGGBBAA / \#RRRGGGBBBAAA, or labelled \#RrrGggBbbAaa / \#RrrrGgggBbbbAaaa. Alpha is optional. E.g \#123456, \#12345678, \#012034056, \#012034056078 or \#R12G34B56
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

    operator Color() const { return value; } ///< lets it be passed straight to raylib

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

    void SetRed(unsigned char value); ///< sets the red channel, leaves the others
    static Color SetRed(unsigned char value, Color colour); ///< given colour with its red channel replaced
    void SetGreen(unsigned char value); ///< sets the green channel, leaves the others
    static Color SetGreen(unsigned char value, Color colour); ///< given colour with its green channel replaced
    void SetBlue(unsigned char value); ///< sets the blue channel, leaves the others
    static Color SetBlue(unsigned char value, Color colour); ///< given colour with its blue channel replaced
    void SetAlpha(unsigned char value); ///< sets the alpha channel, leaves the others
    static Color SetAlpha(unsigned char value, Color colour); ///< given colour with its alpha channel replaced

private:
    Color value = LIGHTGRAY; ///< Raylib's colour
    bool hex = false;        ///< whether custom literals are reported in hex or dec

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
    static ColourLayout DetectLayout(const std::string& s); ///< works out a literal's form; throws std::invalid_argument if there's none that fits
    static Color ParseLiteral(const std::string& s); ///< reads a literal; throws std::invalid_argument if it's malformed
};

/**
 *  @brief Optional colour override.
 *  @details Holds either a Colour or nothing. When unset, the widget's default
 *           colour applies. Every method other than SetColour, GetColourString,
 *           IsOverridden, ClearOverride and the comparison operators throws
 *           std::logic_error when no colour is set - check IsOverridden() first.
 *  @see CPPFX::Colour
 */
class OverrideColour : public Property {
public:
    /**
     *  @brief Default constructor. Starts unset.
     */
    explicit OverrideColour(Item* owner = nullptr, const std::string& ID = "") : Property("OverrideColour", owner, ID) {}
    OverrideColour(const OverrideColour&) = default; ///< copies the colour, without an owner
    OverrideColour& operator=(const OverrideColour& other); ///< copies the colour, keeping its own ID and owner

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

    /**
     *  @brief Sets colour using its name or a custom literal.
     *  @param colour colour's name, or a custom literal, in any form Colour::SetColour takes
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
     *           name - #1E90FF rather than #030144255. Both forms are
     *           always accepted on input.
     *  @throws std::logic_error if no colour is set
     *  @see SetLiteralBase
     */
    void SetHex();
    /**
     *  @brief Sets custom colour literals to be reported in decimal.
     *  @details Affects GetColourString only, and only for colours with no
     *           name - #030144255 rather than #1E90FF. Both forms are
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
     *  @brief Reduces the colour's opacity.
     *  @param factor 0.0 fully transparent, 1.0 unchanged
     *  @details Clamps the factor.
     *  @throws std::logic_error if no colour is set
     */
    void FadeTo(float factor);

    /**
     *  @brief Blends this colour towards another.
     *  @param target colour to blend towards
     *  @param factor 0.0 leaves the colour unchanged, 1.0 makes it the target
     *  @details Clamps factor. Blends all four channels, alpha included.
     *  @throws std::logic_error if no colour is set
     */
    void BlendTo(Color target, float factor);
    /**
     *  @overload
     */
    void BlendTo(const Colour& target, float factor);
    /**
     *  @brief Linearly interpolates one of the colour's channels towards a target value.
     *  @param channel channel to modify {'r', 'g', 'b', 'a'}, case-insensitive
     *  @param target value to interpolate towards
     *  @param factor 0.0 leaves the channel unchanged, 1.0 makes it the target
     *  @details Clamps factor. The result is rounded.
     *  @throws std::logic_error if no colour is set
     *  @throws std::invalid_argument if channel isn't one of r, g, b, a
     */
    void LerpTo(char channel, unsigned char target, float factor);

    /**
     *  @brief Compares two overrides by value.
     *  @param other the override to compare against
     *  @return true if both are unset, or both are set and RGBA match.
     *          false if only one is set.
     *  @details Names are ignored - a colour built from "GRAY" equals one
     *           built from "#828282".
     */
    bool operator==(const OverrideColour& other) const;
    /**
     *  @brief Negation of operator==.
     */
    bool operator!=(const OverrideColour& other) const;

private:
    std::optional<Colour> colour = std::nullopt; ///< empty means unset

    Colour& Checked(const char* func); ///< the colour; throws std::logic_error naming func if unset
    const Colour& Checked(const char* func) const; ///< the colour; throws std::logic_error naming func if unset
};

}

#endif // CPPFX_COLOUR_H
