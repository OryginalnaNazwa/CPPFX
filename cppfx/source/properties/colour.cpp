#include "../../include/CPPFX/properties/colour.hpp"
#include "../../include/CPPFX/macros.hpp"
#include <algorithm>      // for transform
#include <cctype>         // for toupper, tolower
#include <charconv>       // for from_chars
#include <cstddef>        // for size_t
#include <cstdio>         // for snprintf
#include <stdexcept>      // for invalid_argument, out_of_range, logic_error
#include <system_error>   // for errc
#include <unordered_map>  // for unordered_map
#include <utility>        // for pair

using namespace CPPFX;

struct Colour::ColourLayout {
    int width;       // 2 = hex, 3 = dec
    int channels;    // 3 = no alpha, 4 = alpha given
    bool labelled;   // #RrrGggBbb rather than #RRGGBB
};

// --- Colour ---

void Colour::SetColour(const std::string& col) {
    try {
        value = StringToColour(Normalise(col));
    } catch (const std::out_of_range& e) {
        CPPFX_THROW_PROPERTY(std::out_of_range, e.what());
    } catch (const std::invalid_argument& e) {
        CPPFX_THROW_PROPERTY(std::invalid_argument, e.what());
    }
}

void Colour::SetColour(Color col) {
    value   = col;
}

std::string Colour::GetColourString() const {
    return ColourToString(value);
}

Color Colour::GetColour() const {
    return value;
}

void Colour::SetHex() {
    hex = true;
}

void Colour::SetDec() {
    hex = false;
}

void Colour::SetLiteralBase(bool hex) {
    this->hex = hex;
}

bool Colour::IsHex() const {
    return hex;
}

bool Colour::operator==(const Colour& other) const {
    return value.r == other.value.r && value.g == other.value.g
        && value.b == other.value.b && value.a == other.value.a;
}

bool Colour::operator!=(const Colour& other) const {
    return !(*this == other);
}

void Colour::FadeTo(float factor) {
    SetColour(Colour::Fade(value, factor));
}

Color Colour::Fade(Color colour, float factor) {
    if (factor < 0.0f) factor = 0.0f;
    if (factor > 1.0f) factor = 1.0f;

    colour.a = static_cast<unsigned char>(colour.a * factor + 0.5f);
    return colour;
}

Colour Colour::Fade(const Colour& colour, float factor) {
   Colour c = colour;
   c.SetColour(Colour::Fade(colour.GetColour(), factor));
   return c;
}

void Colour::BlendTo(Color target, float factor) {
   SetColour(Colour::Blend(value, target, factor));
}

void Colour::BlendTo(const Colour& target, float factor) {
    BlendTo(target.GetColour(), factor);
}

Color Colour::Blend(Color colour, Color target, float factor) {
    Color c = Color{
        Colour::Lerp(colour.r, target.r, factor),
        Colour::Lerp(colour.g, target.g, factor),
        Colour::Lerp(colour.b, target.b, factor),
        Colour::Lerp(colour.a, target.a, factor)
    };
    return c;
}

Colour Colour::Blend(const Colour& colour, const Colour& target, float t) {
    Colour c = colour;
    c.SetColour(Colour::Blend(colour.GetColour(), target.GetColour(), t));
    return c;
}

void Colour::LerpTo(char channel, unsigned char target, float factor) {
    channel = static_cast<char>(std::tolower(static_cast<unsigned char>(channel)));
    switch (channel) {
    case 'a':
        value.a = Colour::Lerp(value.a, target, factor);
        break;
    case 'b':
        value.b = Colour::Lerp(value.b, target, factor);
        break;
    case 'g':
        value.g = Colour::Lerp(value.g, target, factor);
        break;
    case 'r':
        value.r = Colour::Lerp(value.r, target, factor);
        break;
    default:
        CPPFX_THROW_PROPERTY(std::invalid_argument, std::string("Lerping failed: parameter ") + channel + " is not a channel {r, g, b, a}.");
    }
}

unsigned char Colour::Lerp(unsigned char value, unsigned char target, float factor) {
    if (factor <= 0.0f) factor = 0.0f;
    else if (factor >= 1.0f) factor = 1.0f;
    return static_cast<unsigned char>(value + (static_cast<float>(target) - value) * factor + 0.5f);
}

void Colour::SetRed(unsigned char value) {
    SetColour(Colour::SetRed(value, this->value));
}

Color Colour::SetRed(unsigned char value, Color colour) {
    colour.r = value;
    return colour;
}

void Colour::SetGreen(unsigned char value) {
    SetColour(Colour::SetGreen(value, this->value));
}

Color Colour::SetGreen(unsigned char value, Color colour) {
    colour.g = value;
    return colour;
}

void Colour::SetBlue(unsigned char value) {
    SetColour(Colour::SetBlue(value, this->value));
}

Color Colour::SetBlue(unsigned char value, Color colour) {
    colour.b = value;
    return colour;
}

void Colour::SetAlpha(unsigned char value) {
    SetColour(Colour::SetAlpha(value, this->value));
}

Color Colour::SetAlpha(unsigned char value, Color colour) {
    colour.a = value;
    return colour;
}

Color Colour::StringToColour(const std::string& s) {
    if (s.empty()) CPPFX_THROW_NO_ITEM(std::invalid_argument, "Colour", "StringToColour", "Colour cannot be empty.");
    if (s.front() == '#') return ParseLiteral(s); // custom colours start with #

    static const std::unordered_map<std::string, Color> colourMap = {
        {"BLANK",       BLANK},
        {"WHITE",       WHITE},
        {"BLACK",       BLACK},
        {"RED",         RED},
        {"GREEN",       GREEN},
        {"BLUE",        BLUE},
        {"YELLOW",      YELLOW},
        {"ORANGE",      ORANGE},
        {"PURPLE",      PURPLE},
        {"PINK",        PINK},
        {"RAYWHITE",    RAYWHITE},
        {"DARKGRAY",    DARKGRAY},  {"DARKGREY",    DARKGRAY},
        {"GRAY",        GRAY},      {"GREY",        GRAY},
        {"LIGHTGRAY",   LIGHTGRAY}, {"LIGHTGREY",   LIGHTGRAY},
        {"DARKGREEN",   DARKGREEN},
        {"DARKBLUE",    DARKBLUE},
        {"DARKPURPLE",  DARKPURPLE},
        {"DARKBROWN",   DARKBROWN},
        {"BROWN",       BROWN},
        {"BEIGE",       BEIGE},
        {"MAGENTA",     MAGENTA},
        {"VIOLET",      VIOLET},
        {"SKYBLUE",     SKYBLUE},
        {"LIME",        LIME},
        {"GOLD",        GOLD},
        {"MAROON",      MAROON}
    };

    const auto it = colourMap.find(s);
    if (it != colourMap.end()) return it->second;

    CPPFX_THROW_NO_ITEM(std::out_of_range, "Colour", "StringToColour", "No colour found.");
}

std::string Colour::ColourToString(Color c) const {
    static const std::pair<Color, const char*> NAMED_COLOURS[] = {
        {BLANK,      "BLANK"},
        {WHITE,      "WHITE"},
        {BLACK,      "BLACK"},
        {RED,        "RED"},
        {GREEN,      "GREEN"},
        {BLUE,       "BLUE"},
        {YELLOW,     "YELLOW"},
        {ORANGE,     "ORANGE"},
        {PURPLE,     "PURPLE"},
        {PINK,       "PINK"},
        {RAYWHITE,   "RAYWHITE"},
        {DARKGRAY,   "DARKGRAY"},
        {GRAY,       "GRAY"},
        {LIGHTGRAY,  "LIGHTGRAY"},
        {DARKGREEN,  "DARKGREEN"},
        {DARKBLUE,   "DARKBLUE"},
        {DARKPURPLE, "DARKPURPLE"},
        {DARKBROWN,  "DARKBROWN"},
        {BROWN,      "BROWN"},
        {BEIGE,      "BEIGE"},
        {MAGENTA,    "MAGENTA"},
        {VIOLET,     "VIOLET"},
        {SKYBLUE,    "SKYBLUE"},
        {LIME,       "LIME"},
        {GOLD,       "GOLD"},
        {MAROON,     "MAROON"}
        // British spellings are skipped
    };

    for (const auto& [value, colourName] : NAMED_COLOURS)
        if (c.r == value.r && c.g == value.g && c.b == value.b && c.a == value.a)
            return colourName;

    char buf[20];
    if (hex) {
        if (c.a == 255) std::snprintf(buf, sizeof(buf), "#%02X%02X%02X", c.r, c.g, c.b); // alpha is optional
        else            std::snprintf(buf, sizeof(buf), "#%02X%02X%02X%02X", c.r, c.g, c.b, c.a);
    } else {
        if (c.a == 255) std::snprintf(buf, sizeof(buf), "#%03u%03u%03u", c.r, c.g, c.b);
        else            std::snprintf(buf, sizeof(buf), "#%03u%03u%03u%03u", c.r, c.g, c.b, c.a);
    }
    return buf;
}

std::string Colour::Normalise(const std::string& str) {
    std::string out = str;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return out;
}

Colour::ColourLayout Colour::DetectLayout(const std::string& s) {
    const auto Fail = [&s]() {
        CPPFX_THROW_NO_ITEM(std::invalid_argument, "Colour", "DetectLayout", "Invalid colour: " + s + ". Expected #RRGGBB or #RRGGBBAA (hex),"
            " #RRRGGGBBB or #RRRGGGBBBAAA (dec), or labelled #RrrGggBbb[Aaa] / #RrrrGgggBbbb[Aaaa]."
            " Alpha is optional and defaults to opaque.");
    };

    if (s.size() < 2 || s.front() != '#') Fail();

    // Plain: the length alone decides, since 6, 8, 9 and 12 digits don't overlap.
    if (s[1] != 'R') {
        switch (s.size() - 1) {
            case 6:  return {2, 3, false};
            case 8:  return {2, 4, false};
            case 9:  return {3, 3, false};
            case 12: return {3, 4, false};
            default: Fail();
        }
    }

    // Labelled: 'R' is not a digit in either base, so it can't start a plain literal.
    // 'G' isn't either, so the first one is the green label.
    const std::size_t g = s.find('G');
    if (g != 4 && g != 5) Fail();

    ColourLayout layout{static_cast<int>(g) - 2, 0, true};

    // Each channel costs one label plus `width` digits; the '#' is the +1.
    const std::size_t stride = static_cast<std::size_t>(layout.width) + 1;
    if (s.size() == 1 + 3 * stride)      layout.channels = 3;
    else if (s.size() == 1 + 4 * stride) layout.channels = 4;
    else                                 Fail();

    return layout;
}

Color Colour::ParseLiteral(const std::string& s) {
    const ColourLayout layout = DetectLayout(s);
    const int base = (layout.width == 2) ? 16 : 10;
    const char labels[4] = {'R', 'G', 'B', 'A'};

    unsigned char values[4] = {0, 0, 0, 255};   // alpha defaults to opaque
    std::size_t pos = 1;

    for (int i = 0; i < layout.channels; ++i) {
        if (layout.labelled && s.at(pos++) != labels[i])
            CPPFX_THROW_NO_ITEM(std::invalid_argument, "Colour", "ParseLiteral", "Invalid colour: " + s + ". Expected '"
                + labels[i] + "' at index " + std::to_string(pos - 1) + ".");

        unsigned parsed{};
        const char* first = s.data() + pos;
        const char* last  = first + layout.width;
        const auto [ptr, ec] = std::from_chars(first, last, parsed, base);
        if (ec != std::errc{} || ptr != last || parsed > 255)
            CPPFX_THROW_NO_ITEM(std::invalid_argument, "Colour", "ParseLiteral", "Invalid colour: " + s + ". Bad "
                + labels[i] + " channel.");

        values[i] = static_cast<unsigned char>(parsed);
        pos += layout.width;
    }

    return Color{values[0], values[1], values[2], values[3]};
}

// --- OverrideColour ---

OverrideColour& OverrideColour::operator=(const OverrideColour& other) {
    if (!other.colour) {
        colour.reset();
        return *this;
    }
    if (!colour) colour.emplace(owner, ID);
    *colour = *other.colour;
    return *this;
}

bool OverrideColour::IsOverridden() const {
    return colour.has_value();
}

Colour OverrideColour::GetOverride() const { return Checked(__func__); }

void OverrideColour::ClearOverride() {
    colour.reset();
}

void OverrideColour::SetColour(const std::string& col) {
    Color parsed;
    try {
        parsed = Colour(col).GetColour(); // throws before the override changes
    } catch (const std::out_of_range& e) {
        CPPFX_THROW_PROPERTY(std::out_of_range, e.what());
    } catch (const std::invalid_argument& e) {
        CPPFX_THROW_PROPERTY(std::invalid_argument, e.what());
    }
    if (!colour) colour.emplace(owner, ID);
    colour->SetColour(parsed);
}

void OverrideColour::SetColour(Color col) {
    if (!colour) colour.emplace(owner, ID);
    colour->SetColour(col);
}

std::string OverrideColour::GetColourString() const {
    if (!colour) return "NONE";
    return colour->GetColourString();
}

Color OverrideColour::GetColour() const { return Checked(__func__).GetColour(); }

void OverrideColour::SetHex()                  { Checked(__func__).SetHex(); }
void OverrideColour::SetDec()                  { Checked(__func__).SetDec(); }
void OverrideColour::SetLiteralBase(bool hex)  { Checked(__func__).SetLiteralBase(hex); }
bool OverrideColour::IsHex() const             { return Checked(__func__).IsHex(); }
void OverrideColour::FadeTo(float factor)      { Checked(__func__).FadeTo(factor); }
void OverrideColour::BlendTo(Color target, float factor) { Checked(__func__).BlendTo(target, factor); }
void OverrideColour::BlendTo(const Colour& target, float factor) { Checked(__func__).BlendTo(target, factor); }
void OverrideColour::LerpTo(char channel, unsigned char target, float factor) { Checked(__func__).LerpTo(channel, target, factor); }

bool OverrideColour::operator==(const OverrideColour& other) const {
    if (!colour && !other.IsOverridden()) return true;
    if (!colour || !other.IsOverridden()) return false;
    const Color a = colour->GetColour();
    const Color b = other.colour->GetColour();
    return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
}

bool OverrideColour::operator!=(const OverrideColour& other) const {
    return !(*this == other);
}

Colour& OverrideColour::Checked(const char* func) {
    if (!colour) CPPFX_THROW_PROPERTY(std::logic_error, std::string(func) + ": colour not set");
    return *colour;
}

const Colour& OverrideColour::Checked(const char* func) const {
    if (!colour) CPPFX_THROW_PROPERTY(std::logic_error, std::string(func) + ": colour not set");
    return *colour;
}
