#include "../include/CPPFX/properties.hpp"
#include <cctype>          // for toupper, tolower
#include <algorithm>        // for transform, sort, unique
#include <stdexcept>        // for invalid_argument
#include <unordered_map>    // for unordered map
#include <charconv>         // for from_chars
#include <memory>           // for shared_ptr
#include <sstream>          // for ostringstream
#include <set>              // for set
#include <vector>           // for vector
#include <cstdio>           // for snprintf
#include <string>
#include <cmath>            // for isfinite

using namespace CPPFX;

// --- Properties ---

// --- Colour ---

struct Colour::ColourLayout {
    int width;       // 2 = hex, 3 = dec
    int channels;    // 3 = no alpha, 4 = alpha given
    bool labelled;   // #RrrGggBbb rather than #RRGGBB
};


std::string Colour::Normalise(const std::string& str) {
    std::string out = str;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return out;
}

Colour::ColourLayout Colour::DetectLayout(const std::string& s) {
    const auto Fail = [&s]() {
        throw std::invalid_argument("Invalid colour: " + s + ". Expected #RRGGBB or #RRGGBBAA (hex),"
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
            throw std::invalid_argument("Invalid colour: " + s + ". Expected '"
                + labels[i] + "' at index " + std::to_string(pos - 1) + ".");

        unsigned parsed{};
        const char* first = s.data() + pos;
        const char* last  = first + layout.width;
        const auto [ptr, ec] = std::from_chars(first, last, parsed, base);
        if (ec != std::errc{} || ptr != last || parsed > 255)
            throw std::invalid_argument("Invalid colour: " + s + ". Bad "
                + labels[i] + " channel.");

        values[i] = static_cast<unsigned char>(parsed);
        pos += layout.width;
    }

    return Color{values[0], values[1], values[2], values[3]};
}


Color Colour::StringToColour(const std::string& s) {
    if (s.empty()) throw std::invalid_argument("Colour cannot be empty.");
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

    throw std::out_of_range("No colour found.");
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


void Colour::SetColour(const std::string& col) {
    const std::string norm = Normalise(col);
    value     = StringToColour(norm);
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

unsigned char Colour::Lerp(unsigned char value, unsigned char target, float factor) {
    if (factor <= 0.0f) factor = 0.0f;
    else if (factor >= 1.0f) factor = 1.0f;
    return static_cast<unsigned char>(value + (static_cast<float>(target) - value) * factor + 0.5f);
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
        throw std::invalid_argument(std::string("Lerping failed: parameter ") + channel + " is not a channel {r, g, b, a}.");
    }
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

Color Colour::SetGreen(unsigned char value, Color colour) {
    colour.g = value;
    return colour;
}

void Colour::SetGreen(unsigned char value) {
    SetColour(Colour::SetGreen(value, this->value));
}

Color Colour::SetRed(unsigned char value, Color colour) {
    colour.r = value;
    return colour;
}

void Colour::SetRed(unsigned char value) {
    SetColour(Colour::SetRed(value, this->value));
}

Color Colour::SetBlue(unsigned char value, Color colour) {
    colour.b = value;
    return colour;
}

void Colour::SetBlue(unsigned char value) {
    SetColour(Colour::SetBlue(value, this->value));
}

Color Colour::SetAlpha(unsigned char value, Color colour) {
    colour.a = value;
    return colour;
}

void Colour::SetAlpha(unsigned char value) {
    SetColour(Colour::SetAlpha(value, this->value));
}

// - OverrideColour -

void OverrideColour::SetColour(const std::string& col) {
    colour = Colour(col);
}

void OverrideColour::SetColour(Color col) {
    colour = Colour(col);
}

std::string OverrideColour::GetColourString() const {
    if (!colour) return "NONE";
    return colour->GetColourString();
}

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

void OverrideColour::SetHex()                         { Checked(__func__).SetHex(); }
void OverrideColour::SetDec()                         { Checked(__func__).SetDec(); }
void OverrideColour::SetLiteralBase(bool hex)         { Checked(__func__).SetLiteralBase(hex); }
void OverrideColour::FadeTo(float factor)               { Checked(__func__).FadeTo(factor); }
void OverrideColour::BlendTo(Color target, float t)  { Checked(__func__).BlendTo(target, t); }
void OverrideColour::BlendTo(const Colour& target, float t) { Checked(__func__).BlendTo(target, t); }
void OverrideColour::LerpTo(char channel, unsigned char b, float t) { Checked(__func__).LerpTo(channel, b, t); }
Color OverrideColour::GetColour() const { return Checked(__func__).GetColour(); }
bool  OverrideColour::IsHex() const     { return Checked(__func__).IsHex(); }

bool OverrideColour::IsOverridden() const {
    return colour.has_value();
}
Colour OverrideColour::GetOverride() const { return Checked(__func__); }

void OverrideColour::ClearOverride() {
    colour.reset();
}

Colour& OverrideColour::Checked(const char* func) {
    if (!colour) throw std::logic_error(std::string("OverrideColour::") + func + ": colour not set");
    return *colour;
}

const Colour& OverrideColour::Checked(const char* func) const {
    if (!colour) throw std::logic_error(std::string("OverrideColour::") + func + ": colour not set");
    return *colour;
}

// --- Property ---

const std::string& Property::GetFxID() const {
    return fxID;
}

// --- Border ---

void Border::DrawMyself(float x, float y, float width, float height) const {
    if (thickness > 0.0f) {
        if (drawMyself) {
            drawMyself(x, y, width, height);
        } else {
            DrawRectangleLinesEx({x - thickness, y - thickness, width + (2.0f * thickness), height + (2.0f * thickness)}, thickness, colour.GetColour());
        }
    }
}

void Border::SetDrawingMethod(const std::function<void(float x, float y, float width, float height)>& drawMyself) {
    this->drawMyself = drawMyself;
}

void Border::RemoveDrawingMethod() {
    this->drawMyself = nullptr;
}

void Border::SetThickness(float thickness) {
    if (thickness < 0.0f) {
        throw std::invalid_argument("Range error: Negative thickness.");
    } else {
        this->thickness = thickness;
    }
}

float Border::GetThickness() const {
    return thickness;
}

//--- Alignment ---

//--- Setters ---
void Alignment::SetAlignment(const Alignments& alignment) {
    this->alignment = alignment;
}

void Alignment::SetAlignment(const std::string& alignment) {
    this->alignment = StringToAlignment(alignment);
}

Alignment::Alignments Alignment::GetAlignment() const {
    return this->alignment;
}

std::string Alignment::GetAlignmentString() const {
    return AlignmentToString(this->alignment);
}

Alignment::Alignments Alignment::StringToAlignment(const std::string& alignment_string) {
    static const std::unordered_map<std::string, Alignments> map = {
        {"TOP_CENTRE", TOP_CENTRE}, {"TOP_CENTER", TOP_CENTRE}, {"TOP", TOP_CENTRE}, {"ABOVE", TOP_CENTRE}, {"UP", TOP_CENTRE},
        {"TOP_LEFT",   TOP_LEFT},
        {"TOP_RIGHT",  TOP_RIGHT},
        {"CENTRE_LEFT",  CENTRE_LEFT},  {"CENTER_LEFT", CENTRE_LEFT}, {"LEFT", CENTRE_LEFT},
        {"CENTRE",       CENTRE},       {"CENTER", CENTRE}, {"MIDDLE", CENTRE},
        {"CENTRE_RIGHT", CENTRE_RIGHT}, {"CENTER_RIGHT", CENTRE_RIGHT}, {"RIGHT", CENTRE_RIGHT},
        {"BOTTOM_LEFT",   BOTTOM_LEFT},
        {"BOTTOM_CENTRE", BOTTOM_CENTRE}, {"BOTTOM_CENTER", BOTTOM_CENTRE}, {"BOTTOM", BOTTOM_CENTRE}, {"DOWN", BOTTOM_CENTRE}, {"UNDER", BOTTOM_CENTRE},
        {"BOTTOM_RIGHT",  BOTTOM_RIGHT},
    };

    std::string normal = alignment_string;
    std::transform(normal.begin(), normal.end(), normal.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

    auto it = map.find(normal);
    if (it != map.end()) return it->second;
    throw std::invalid_argument("No alignment of such name found: " + alignment_string);
}

std::string Alignment::AlignmentToString(const Alignments& alignment) {
    switch (alignment) {
        case Alignments::TOP_LEFT:      return "TOP_LEFT";
        case Alignments::TOP_CENTRE:    return "TOP_CENTRE";
        case Alignments::TOP_RIGHT:     return "TOP_RIGHT";
        case Alignments::CENTRE_LEFT:   return "CENTRE_LEFT";
        case Alignments::CENTRE:        return "CENTRE";
        case Alignments::CENTRE_RIGHT:  return "CENTRE_RIGHT";
        case Alignments::BOTTOM_LEFT:   return "BOTTOM_LEFT";
        case Alignments::BOTTOM_CENTRE: return "BOTTOM_CENTRE";
        case Alignments::BOTTOM_RIGHT:  return "BOTTOM_RIGHT";
    }
    throw std::invalid_argument("No alignment found");
}

bool Alignment::IsRightAlignment() const {
    return alignment == Alignment::Alignments::TOP_RIGHT || alignment == Alignment::Alignments::CENTRE_RIGHT || alignment == Alignment::Alignments::BOTTOM_RIGHT;
}

bool Alignment::IsLeftAlignment() const {
    return alignment == Alignment::Alignments::TOP_LEFT || alignment == Alignment::Alignments::CENTRE_LEFT || alignment == Alignment::Alignments::BOTTOM_LEFT;
}

bool Alignment::IsCentreColumnAlignment() const {
    return alignment == Alignment::Alignments::TOP_CENTRE || alignment == Alignment::Alignments::CENTRE || alignment == Alignment::Alignments::BOTTOM_CENTRE;
}

bool Alignment::IsCentreRowAlignment() const {
    return alignment == Alignment::Alignments::CENTRE_LEFT || alignment == Alignment::Alignments::CENTRE || alignment == Alignment::Alignments::CENTRE_RIGHT;
}

bool Alignment::IsBottomAlignment() const {
    return alignment == Alignment::Alignments::BOTTOM_CENTRE || alignment == Alignment::Alignments::BOTTOM_LEFT || alignment == Alignment::Alignments::BOTTOM_RIGHT;
}

bool Alignment::IsTopAlignment() const {
    return alignment == Alignment::Alignments::TOP_CENTRE || alignment == Alignment::Alignments::TOP_LEFT || alignment == Alignment::Alignments::TOP_RIGHT;
}

float Alignment::GetAlignedX(float boxX, float contentWidth, float boxWidth) const {
    if (contentWidth < 0.0f) {
        throw std::invalid_argument("Cannot align x: negative content's width");
    }
    if (boxWidth < 0.0f) {
        throw std::invalid_argument("Cannot align x: negative box's width");
    }
    switch (alignment) {
        case TOP_LEFT:
        case CENTRE_LEFT:
        case BOTTOM_LEFT: return boxX; // left is the default
        case TOP_CENTRE:
        case CENTRE:
        case BOTTOM_CENTRE: return boxX + (boxWidth / 2.0f) - (contentWidth / 2.0f); // move to the half of the box, move back by half of the alignee
        case TOP_RIGHT:
        case CENTRE_RIGHT:
        case BOTTOM_RIGHT: return (boxX + boxWidth) - contentWidth; // move to the far right, go back by alignee's width
    }
    return boxX; // shouldn't happen
}

float Alignment::GetAlignedY(float boxY, float contentHeight, float boxHeight) const {
    if (boxHeight < 0.0f) {
        throw std::invalid_argument("Cannot align y: negative box's height");
    }
    if (contentHeight < 0.0f) {
        throw std::invalid_argument("Cannot align y: negative content's height");
    }

    switch (alignment) {
        case TOP_LEFT:
        case TOP_CENTRE:
        case TOP_RIGHT:  return boxY; // top is the default
        case CENTRE_LEFT:
        case CENTRE:
        case CENTRE_RIGHT: return boxY + (boxHeight / 2.0f) - (contentHeight / 2.0f); // move to the half of the box, move back by half of the alignee
        case BOTTOM_CENTRE:
        case BOTTOM_LEFT:
        case BOTTOM_RIGHT: return (boxY + boxHeight) - contentHeight; // move to the far down, go back by alignee's height
    }
    return boxY; // shouldn't happen
}

Vector2 Alignment::GetAlignedXY(float boxX, float boxY, float boxWidth, float boxHeight,
                                float contentWidth, float contentHeight) const {
    return Vector2{ GetAlignedX(boxX, contentWidth,  boxWidth),
                    GetAlignedY(boxY, contentHeight, boxHeight) };
}

//------Font--------

void CPPFX::Font::AppendCodepoint(std::string& text, int codepoint) {
    int size = 0;
    const char* utf8 = ::CodepointToUTF8(codepoint, &size);
    if (utf8 != nullptr && size > 0) {
        text.append(utf8, static_cast<std::size_t>(size));
    }
}

void CPPFX::Font::PopBackCodepoint(std::string& text) {
    if (text.empty()) return;
    // continuation bytes are 10xxxxxx - strip them, then the lead byte
    while (text.size() > 1 &&
           (static_cast<unsigned char>(text.back()) & 0xC0) == 0x80) {
        text.pop_back();
    }
    text.pop_back();
}


void CPPFX::Font::SetFilePath(const std::string& path) {
    if (path.empty()) {
        throw std::invalid_argument("In Font: The file name is empty.");
    }
    filePath = path;
}

const std::string& CPPFX::Font::GetFilePath() const {
    return filePath;
}

void CPPFX::Font::ClearFilePath() {
    filePath = "";
}

void CPPFX::Font::LoadFont() {
    if (filePath.empty()) {
        throw std::runtime_error("In Font: No file path set.");
    }
    LoadFont(filePath);
}

void CPPFX::Font::LoadFont(const std::string& fileName) {
    if (fileName.empty()) {
        throw std::invalid_argument("In Font: The file name is empty.");
    }
     if (!::FileExists(fileName.c_str())) {
        throw std::runtime_error("In Font: No file at " + fileName +
                                 " (working directory is " +
                                 ::GetWorkingDirectory() + ").");
    }
    if (codepoints.empty()) {
        AppendPreset(codepoints, Charset::LATIN_EXTENDED);
        NormaliseCharset(codepoints);
    }

    int size = (loadSize > 0) ? loadSize : static_cast<int>(fontSize);
    if (size <= 0) size = 20;

        ::Font loaded = ::LoadFontEx(fileName.c_str(), size,
                                 codepoints.data(),
                                 static_cast<int>(codepoints.size()));

    // raylib hands back the default font when it cannot parse the file, and that
    // font passes IsFontValid - so compare the atlas as well. Without this the
    // bilinear filter below would be applied to the shared default atlas.
    if (!::IsFontValid(loaded) ||
        loaded.texture.id == ::GetFontDefault().texture.id) {
        ::UnloadFont(loaded);   // no-op on the default font, raylib guards it
        throw std::runtime_error("In Font: Font at " + fileName +
                                 " did not load correctly - unsupported format "
                                 "or no glyphs for the requested charset.");
    }

    // smoother when drawn at a size other than the one it was baked at
    ::SetTextureFilter(loaded.texture, TEXTURE_FILTER_BILINEAR);

    // The deleter is what makes this work: when the last Font sharing this
    // atlas goes away, the atlas is unloaded, exactly once.
    font = std::shared_ptr<::Font>(new ::Font(loaded), [](::Font* f) {
            if (::IsWindowReady()) {
                ::UnloadFont(*f);
            } else {
                // context is gone and took the texture with it; free only CPU memory
                CPPFX_WARN("Font unloaded after Close() call. Use UnloadFont first.");
                ::UnloadFontData(f->glyphs, f->glyphCount);
                ::MemFree(f->recs);
            }
            delete f;
        });
    atlasID = NextAtlasID();
    loadedFrom = fileName;
    warnedCodepoints.clear();

#ifndef NDEBUG
    const std::vector<int> missing = ValidateCharset();
    if (!missing.empty()) {
        std::ostringstream out;
        out << fileName << " has no glyph for " << missing.size()
            << " requested codepoint(s):";
        std::size_t shown = 0;
        for (int cp : missing) {
            if (shown++ >= 12) { out << " ..."; break; }
            std::string glyph;
            AppendCodepoint(glyph, cp);
            out << " " << glyph;
        }
        CPPFX_WARN(out.str());
        for (int cp : missing) warnedCodepoints.insert(cp);
    }
#endif
}

void CPPFX::Font::UnloadFont() {
    font.reset();               // drops one share; unloads only if it was the last
    atlasID = 0;
    loadedFrom.clear();
    warnedCodepoints.clear();
}

bool CPPFX::Font::IsFontValid() const {
    return font && ::IsFontValid(*font);
}

bool CPPFX::Font::IsDefaultFont() const {
    return !font;
}

long CPPFX::Font::GetShareCount() const {
    return font ? static_cast<long>(font.use_count()) : 0L;
}

void CPPFX::Font::SetFont(const ::Font& newFont) {
    if (!::IsFontValid(newFont)) {
        throw std::invalid_argument("In Font: New font was not loaded correctly.");
    }
    // no-op deleter: somebody else owns this atlas, we only borrow it
    font = std::shared_ptr<::Font>(new ::Font(newFont),
                                   [](::Font* f) { delete f; });
    atlasID = NextAtlasID();
    loadedFrom.clear();       // borrowed - never reload over the top of it
    warnedCodepoints.clear();
}

::Font CPPFX::Font::GetFont() const {
    return Resolve();
}

void CPPFX::Font::ClearFont() {
    UnloadFont();
}

::Font CPPFX::Font::Resolve() const {
    return font ? *font : ::GetFontDefault();
}

void CPPFX::Font::SetFontSize(float size) {
    if (size < 0.0f) {
        throw std::invalid_argument("In Font: Negative font size.");
    }
    if (size == 0.0f) {
        CPPFX_WARN("Font size set to 0. It will not be visible.");
    }
    fontSize = size;
}

float CPPFX::Font::GetFontSize() const {
    return fontSize;
}

void CPPFX::Font::SetLoadSize(int size) {
    if (size < 0) {
        throw std::invalid_argument("In Font: Negative load size.");
    }
    loadSize = size;
    ReloadIfLoaded();
}

int CPPFX::Font::GetLoadSize() const {
    return loadSize;
}

int CPPFX::Font::GetBaseSize() const {
    return Resolve().baseSize;
}

float CPPFX::Font::GetScaleFactor() const {
    const ::Font f = Resolve();
    return (f.baseSize > 0) ? (fontSize / static_cast<float>(f.baseSize)) : 1.0f;
}

void CPPFX::Font::SetSpacing(float spacing) {
    this->spacing = spacing;
}

float CPPFX::Font::GetSpacing() const {
    // matches raylib's own DrawText, which uses fontSize / 10
    return (spacing < 0.0f) ? (fontSize / 10.0f) : spacing;
}

void CPPFX::Font::SetAutoSpacing() {
    spacing = -1.0f;
}

bool CPPFX::Font::IsAutoSpacing() const {
    return spacing < 0.0f;
}

void CPPFX::Font::SetLineSpacing(float spacing) {
    lineSpacing = spacing;
}

float CPPFX::Font::GetLineSpacing() const {
    return lineSpacing;
}

void CPPFX::Font::ApplyLineSpacing() const {
    // raylib keeps this in a global, so never assume it survived another widget
    ::SetTextLineSpacing(static_cast<int>(lineSpacing));
}

void CPPFX::Font::AppendPreset(std::vector<int>& target, Charset preset) {
    switch (preset) {
        case Charset::LATIN_EXTENDED:
            for (int c = 0x0100; c <= 0x017F; ++c) target.push_back(c);
            [[fallthrough]];
        case Charset::LATIN_1:
            for (int c = 0x00A0; c <= 0x00FF; ++c) target.push_back(c);
            break;
        case Charset::CYRILLIC:
            for (int c = 0x0400; c <= 0x04FF; ++c) target.push_back(c);
            break;
        case Charset::GREEK:
            for (int c = 0x0370; c <= 0x03FF; ++c) target.push_back(c);
            break;
        case Charset::ASCII:
        default:
            break;
    }
}

void CPPFX::Font::NormaliseCharset(std::vector<int>& target) {
    // ASCII is never optional - losing space or '?' is a miserable afternoon
    for (int c = 0x20; c <= 0x7E; ++c) target.push_back(c);
    std::sort(target.begin(), target.end());
    target.erase(std::unique(target.begin(), target.end()), target.end());
}

void CPPFX::Font::SetCharset(Charset preset) {
    std::vector<int> cps;
    AppendPreset(cps, preset);
    NormaliseCharset(cps);
    codepoints = cps;
    ReloadIfLoaded();
}

void CPPFX::Font::AddCharset(Charset preset) {
    if (codepoints.empty()) AppendPreset(codepoints, Charset::LATIN_EXTENDED);
    AppendPreset(codepoints, preset);
    NormaliseCharset(codepoints);
    ReloadIfLoaded();
}

void CPPFX::Font::SetCharset(const std::string& sampleText) {
    if (sampleText.empty()) {
        throw std::invalid_argument("In Font: The charset sample is empty.");
    }
    int count = 0;
    int* cps = ::LoadCodepoints(sampleText.c_str(), &count);
    std::vector<int> result(cps, cps + count);   // LoadCodepoints does not dedupe
    ::UnloadCodepoints(cps);

    NormaliseCharset(result);
    codepoints = result;
    ReloadIfLoaded();
}

void CPPFX::Font::AddCharset(const std::string& sampleText) {
    if (sampleText.empty()) {
        throw std::invalid_argument("In Font: The charset sample is empty.");
    }
    if (codepoints.empty()) AppendPreset(codepoints, Charset::LATIN_EXTENDED);
    int count = 0;
    int* cps = ::LoadCodepoints(sampleText.c_str(), &count);
    codepoints.insert(codepoints.end(), cps, cps + count);
    ::UnloadCodepoints(cps);

    NormaliseCharset(codepoints);
    ReloadIfLoaded();
}

void CPPFX::Font::SetCharset(const std::vector<int>& codepoints) {
    if (codepoints.empty()) {
        throw std::invalid_argument("In Font: The charset is empty.");
    }
    std::vector<int> result = codepoints;
    NormaliseCharset(result);
    this->codepoints = result;
    ReloadIfLoaded();
}

std::vector<int> CPPFX::Font::GetCharset() const {
    return codepoints;
}

void CPPFX::Font::ClearCharset() {
    SetCharset(Charset::LATIN_EXTENDED);
}

void CPPFX::Font::ReloadIfLoaded() {
    if (font && !loadedFrom.empty()) {
        LoadFont(std::string(loadedFrom));   // copy: LoadFont reassigns loadedFrom
    }
}

int CPPFX::Font::SafeGlyphIndex(const ::Font& f, int codepoint) {
    if (!IsDrawable(f)) return -1;
    const int i = ::GetGlyphIndex(f, codepoint);   // returns 0 on a bad font
    return (i >= 0 && i < f.glyphCount) ? i : -1;
}

bool CPPFX::Font::HasGlyph(int codepoint) const {
    const ::Font f = Resolve();
    const int i = SafeGlyphIndex(f, codepoint);
    if (i < 0) return false;
    if (f.glyphs[i].value != codepoint) return false;   // fell back to '?'
    if (codepoint == ' ' || codepoint == 0x00A0 || codepoint == 0x00AD) return true;
    return f.recs[i].width > 0.0f || f.glyphs[i].advanceX > 0;
}

std::vector<int> CPPFX::Font::FindMissingGlyphs(const std::string& text) const {
    std::set<int> missing;
    const char* ptr = text.c_str();
    while (*ptr != '\0') {
        int size = 0;
        const int cp = ::GetCodepointNext(ptr, &size);
        if (cp != '\n' && cp != '\t' && cp != '\r' && !HasGlyph(cp)) {
            missing.insert(cp);
        }
        ptr += (size > 0) ? size : 1;
    }
    return std::vector<int>(missing.begin(), missing.end());
}

bool CPPFX::Font::CanRender(const std::string& text) const {
    return FindMissingGlyphs(text).empty();
}

std::vector<int> CPPFX::Font::ValidateCharset() const {
    std::vector<int> missing;
    if (!font) return missing;
    for (int cp : codepoints) {
        if (!HasGlyph(cp)) missing.push_back(cp);
    }
    return missing;
}

void CPPFX::Font::WarnAboutMissingGlyphs(const std::string& text,
                                         const std::string& context) const {
#ifdef NDEBUG
    (void)text;
    (void)context;
#else
    const std::vector<int> missing = FindMissingGlyphs(text);
    std::ostringstream out;
    std::size_t fresh = 0;

    for (int cp : missing) {
        if (!warnedCodepoints.insert(cp).second) continue;
        std::string glyph;
        AppendCodepoint(glyph, cp);
        out << " " << glyph << " (U+" << std::uppercase << std::hex << cp
            << std::dec << ")";
        ++fresh;
    }

    if (fresh > 0) {
        CPPFX_WARN((context.empty() ? std::string("Font") : context)
                   << " cannot render:" << out.str()
                   << ". Widen the charset before loading, or use a font that has them.");
    }
#endif
}

void CPPFX::Font::DrawText(const std::string& text, float x, float y,
                           Color tint) const {
    const ::Font f = Resolve();
    if (!IsDrawable(f)) return;   // no GL context yet, nothing to draw with
    ApplyLineSpacing();
    ::DrawTextEx(f, text.c_str(), Vector2{x, y}, fontSize, GetSpacing(), tint);
}

void CPPFX::Font::DrawText(const std::string& text, float x, float y) const {
    DrawText(text, x, y, colour.GetColour());
}

void CPPFX::Font::DrawText(const std::string& text, Vector2 position) const {
    DrawText(text, position.x, position.y, colour.GetColour());
}

void CPPFX::Font::DrawTextPro(const std::string& text, Vector2 position,
                              Vector2 origin, float rotation) const {
    const ::Font f = Resolve();
    if (!IsDrawable(f)) return;
    ApplyLineSpacing();
    ::DrawTextPro(f, text.c_str(), position, origin, rotation,
                  fontSize, GetSpacing(), colour.GetColour());
}

float CPPFX::Font::GetInkHeight(const std::string& text) const {
    const float lineBox = MeasureTextHeight(text);
    if (lineBox <= 0.0f) return 0.0f;
    // the line box is fontSize tall, the ink in it is capHeight - drop the rest
    return lineBox - (fontSize - GetCapHeight());
}

Vector2 CPPFX::Font::GetInkSize(const std::string& text) const {
    return Vector2{ MeasureTextWidth(text), GetInkHeight(text) };
}

void CPPFX::Font::DrawTextAt(const std::string& text, Vector2 inkTopLeft,
                             Color tint) const {
    // caller gave us where the ink goes; DrawTextEx wants the line box top
    DrawText(text, inkTopLeft.x, inkTopLeft.y - GetCapOffset(), tint);
}

void CPPFX::Font::DrawTextAt(const std::string& text, Vector2 inkTopLeft) const {
    DrawTextAt(text, inkTopLeft, colour.GetColour());
}

Vector2 CPPFX::Font::MeasureText(const std::string& text) const {
    const ::Font f = Resolve();
    if (!IsDrawable(f)) return Vector2{0.0f, 0.0f};
    ApplyLineSpacing();
    return ::MeasureTextEx(f, text.c_str(), fontSize, GetSpacing());
}

float CPPFX::Font::MeasureTextWidth(const std::string& text) const {
    return MeasureText(text).x;
}

float CPPFX::Font::MeasureTextHeight(const std::string& text) const {
    return MeasureText(text).y;
}

std::string CPPFX::Font::Truncate(const std::string& text, float maxWidth) const {
    const std::string mark = "...";
    if (MeasureTextWidth(text) <= maxWidth) return text;
    const ::Font f = Resolve();
    if (!IsDrawable(f)) return mark;

    // The sums raylib's MeasureTextEx does, kept running so each longer
    // start of the text costs one glyph instead of measuring it again.
    const float scale = GetScaleFactor();
    const float gap = GetSpacing();
    auto advance = [&f](int codepoint) {
        const int i = ::GetGlyphIndex(f, codepoint);
        return (f.glyphs[i].advanceX > 0) ? static_cast<float>(f.glyphs[i].advanceX)
                                          : f.recs[i].width + static_cast<float>(f.glyphs[i].offsetX);
    };
    const float dot = advance('.');

    float widestLine = 0.0f, line = 0.0f; // summed advances
    int longestLine = 0, lineLength = 0;  // codepoints
    size_t kept = 0;                      // bytes of text that fit with the mark

    const char* ptr = text.c_str();
    while (*ptr != '\0') {
        int size = 0;
        const int codepoint = ::GetCodepointNext(ptr, &size);
        if (size <= 0) size = 1;

        if (codepoint == '\n') {
            widestLine = std::max(widestLine, line);
            longestLine = std::max(longestLine, lineLength);
            line = 0.0f;
            lineLength = 0;
        } else {
            line += advance(codepoint);
            ++lineLength;
        }

        const float width = std::max(widestLine, line + dot + dot + dot) * scale
                          + static_cast<float>(std::max(longestLine, lineLength + 3) - 1) * gap;
        if (width > maxWidth) break;
        ptr += size;
        kept = static_cast<size_t>(ptr - text.c_str());
    }
    return text.substr(0, kept) + mark;
}

float CPPFX::Font::GetCapHeight() const {
    const ::Font f = Resolve();
    const int i = SafeGlyphIndex(f, 'H');
    return (i < 0) ? 0.0f : f.recs[i].height * GetScaleFactor();
}

float CPPFX::Font::GetCapOffset() const {
    const ::Font f = Resolve();
    const int i = SafeGlyphIndex(f, 'H');
    return (i < 0) ? 0.0f : static_cast<float>(f.glyphs[i].offsetY) * GetScaleFactor();
}

float CPPFX::Font::GetVerticalCentreOffset(float boxHeight) const {
    return ((boxHeight - GetCapHeight()) / 2.0f) - GetCapOffset();
}

void CPPFX::Font::DrawAligned(const std::string& text, const Alignment& alignment,
                              float x, float y, float width, float height,
                              Color tint) const {
    const Vector2 ink = GetInkSize(text);
    DrawTextAt(text, alignment.GetAlignedXY(x, y, width, height, ink.x, ink.y), tint);
}

void CPPFX::Font::DrawAligned(const std::string& text, const Alignment& alignment,
                              float x, float y, float width, float height) const {
    DrawAligned(text, alignment, x, y, width, height, colour.GetColour());
}

CPPFX::Font::LayoutKey CPPFX::Font::GetLayoutKey() const {
    return LayoutKey{atlasID, fontSize, GetSpacing(), lineSpacing, IsDrawable(Resolve())};
}

unsigned long long CPPFX::Font::NextAtlasID() {
    static unsigned long long last = 0;
    return ++last;
}

bool CPPFX::Font::IsDrawable(const ::Font& f) {
    return f.texture.id != 0 && ::IsFontValid(f);   // atlas on the GPU, glyphs in RAM
}

const std::string& CPPFX::Font::GetLoadedPath() const {
    return loadedFrom;
}

// - OverrideFont -
void OverrideFont::SetFont(const Font& f) { font = f; }
bool OverrideFont::IsOverridden() const    { return font.has_value(); }
void OverrideFont::ClearOverride()        { font.reset(); }

CPPFX::Font& OverrideFont::Checked(const char* func) {
    if (!font) throw std::logic_error(std::string("OverrideFont::") + func + ": font not set");
    return *font;
}

const CPPFX::Font& OverrideFont::Checked(const char* func) const {
    if (!font) throw std::logic_error(std::string("OverrideFont::") + func + ": font not set");
    return *font;
}

void OverrideFont::SetFilePath(const std::string& path) {
    if (!font) SetFont(Font());
    Checked(__func__).SetFilePath(path);
}

const std::string& OverrideFont::GetFilePath() const   { return Checked(__func__).GetFilePath(); }
void OverrideFont::ClearFilePath()                      { Checked(__func__).ClearFilePath(); }

void OverrideFont::LoadFont() {
    if (!font) {
        Font tempFont;
        tempFont.LoadFont(); // throws anyway, but with a proper error
    }
    Checked(__func__).LoadFont();
}
void OverrideFont::LoadFont(const std::string& fileName) {
    if (!font) {
        Font tempFont;
        tempFont.LoadFont(fileName);
        font = std::move(tempFont);
    } else {
        Checked(__func__).LoadFont(fileName);
    }
}

void OverrideFont::UnloadFont()                         { Checked(__func__).UnloadFont(); }
bool OverrideFont::IsFontValid() const                  { return Checked(__func__).IsFontValid(); }
bool OverrideFont::IsDefaultFont() const                { return Checked(__func__).IsDefaultFont(); }
long OverrideFont::GetShareCount() const                { return Checked(__func__).GetShareCount(); }

void OverrideFont::SetFont(const ::Font& f) {
    if (!font) SetFont(Font());
    Checked(__func__).SetFont(f);
}
::Font OverrideFont::GetFont() const                    { return Checked(__func__).GetFont(); }
void OverrideFont::ClearFont()                          { Checked(__func__).ClearFont(); }

void OverrideFont::SetFontSize(float size)              { Checked(__func__).SetFontSize(size); }
float OverrideFont::GetFontSize() const                 { return Checked(__func__).GetFontSize(); }
void OverrideFont::SetLoadSize(int size)                { Checked(__func__).SetLoadSize(size); }
int OverrideFont::GetLoadSize() const                   { return Checked(__func__).GetLoadSize(); }
int OverrideFont::GetBaseSize() const                   { return Checked(__func__).GetBaseSize(); }

void OverrideFont::SetSpacing(float spacing)            { Checked(__func__).SetSpacing(spacing); }
float OverrideFont::GetSpacing() const                  { return Checked(__func__).GetSpacing(); }
void OverrideFont::SetAutoSpacing()                     { Checked(__func__).SetAutoSpacing(); }
bool OverrideFont::IsAutoSpacing() const                { return Checked(__func__).IsAutoSpacing(); }
void OverrideFont::SetLineSpacing(float spacing)        { Checked(__func__).SetLineSpacing(spacing); }
float OverrideFont::GetLineSpacing() const              { return Checked(__func__).GetLineSpacing(); }

void OverrideFont::SetCharset(Font::Charset preset)     { Checked(__func__).SetCharset(preset); }
void OverrideFont::AddCharset(Font::Charset preset)     { Checked(__func__).AddCharset(preset); }
void OverrideFont::SetCharset(const std::string& s)     { Checked(__func__).SetCharset(s); }
void OverrideFont::SetCharset(const std::vector<int>& c){ Checked(__func__).SetCharset(c); }
void OverrideFont::AddCharset(const std::string& s)     { Checked(__func__).AddCharset(s); }
std::vector<int> OverrideFont::GetCharset() const       { return Checked(__func__).GetCharset(); }
void OverrideFont::ClearCharset()                       { Checked(__func__).ClearCharset(); }

bool OverrideFont::HasGlyph(int codepoint) const        { return Checked(__func__).HasGlyph(codepoint); }
std::vector<int> OverrideFont::FindMissingGlyphs(const std::string& text) const {
    return Checked(__func__).FindMissingGlyphs(text);
}
bool OverrideFont::CanRender(const std::string& text) const { return Checked(__func__).CanRender(text); }
std::vector<int> OverrideFont::ValidateCharset() const  { return Checked(__func__).ValidateCharset(); }
void OverrideFont::WarnAboutMissingGlyphs(const std::string& text, const std::string& context) const {
    Checked(__func__).WarnAboutMissingGlyphs(text, context);
}

void OverrideFont::DrawText(const std::string& text, float x, float y) const {
    Checked(__func__).DrawText(text, x, y);
}
void OverrideFont::DrawText(const std::string& text, Vector2 position) const {
    Checked(__func__).DrawText(text, position);
}
void OverrideFont::DrawText(const std::string& text, float x, float y, Color tint) const {
    Checked(__func__).DrawText(text, x, y, tint);
}
void OverrideFont::DrawTextPro(const std::string& text, Vector2 position,
                               Vector2 origin, float rotation) const {
    Checked(__func__).DrawTextPro(text, position, origin, rotation);
}

float OverrideFont::GetInkHeight(const std::string& text) const { return Checked(__func__).GetInkHeight(text); }
Vector2 OverrideFont::GetInkSize(const std::string& text) const { return Checked(__func__).GetInkSize(text); }
void OverrideFont::DrawTextAt(const std::string& text, Vector2 inkTopLeft) const {
    Checked(__func__).DrawTextAt(text, inkTopLeft);
}
void OverrideFont::DrawTextAt(const std::string& text, Vector2 inkTopLeft, Color tint) const {
    Checked(__func__).DrawTextAt(text, inkTopLeft, tint);
}

Vector2 OverrideFont::MeasureText(const std::string& text) const     { return Checked(__func__).MeasureText(text); }
float OverrideFont::MeasureTextWidth(const std::string& text) const  { return Checked(__func__).MeasureTextWidth(text); }
float OverrideFont::MeasureTextHeight(const std::string& text) const { return Checked(__func__).MeasureTextHeight(text); }
std::string OverrideFont::Truncate(const std::string& text, float maxWidth) const {
    return Checked(__func__).Truncate(text, maxWidth);
}

float OverrideFont::GetCapHeight() const                { return Checked(__func__).GetCapHeight(); }
float OverrideFont::GetCapOffset() const                { return Checked(__func__).GetCapOffset(); }
float OverrideFont::GetVerticalCentreOffset(float boxHeight) const {
    return Checked(__func__).GetVerticalCentreOffset(boxHeight);
}

void OverrideFont::DrawAligned(const std::string& text, const Alignment& alignment,
                               float x, float y, float width, float height) const {
    Checked(__func__).DrawAligned(text, alignment, x, y, width, height);
}
void OverrideFont::DrawAligned(const std::string& text, const Alignment& alignment,
                               float x, float y, float width, float height,
                               Color tint) const {
    Checked(__func__).DrawAligned(text, alignment, x, y, width, height, tint);
}

const std::string& OverrideFont::GetLoadedPath() const { return Checked(__func__).GetLoadedPath(); }
CPPFX::Font OverrideFont::GetOverride() const { return Checked(__func__); }

// --- Callback ---

void Callback::Arm() {
    if (!IsSet()) return;
    armed = true;
}

void Callback::Disarm() {
    armed = false;
}

bool Callback::IsArmed() const {
    return armed;
}

void Callback::Do() {
    if (!IsArmed()) return;
    Disarm();
    if (IsSet()) {
       Execute();
    }
}

void Callback::Execute() {
    auto fn = slot; // in case callback deletes itself
    fn();
}

void Callback::Clear() {
    slot = nullptr;
}

void Callback::Set(const std::function<void()>& func) {
    slot = func;
}

std::function<void()> Callback::Get() const {
    return slot;
}

bool Callback::IsSet() const {
    if (slot) {
        return true;
    }
    return false;
}

void Callback::SetID(const std::string& ID) {
    this->ID = ID;
}

const std::string& Callback::GetID() const {
    return ID;
}

// --- NumberFormat ---

NumberFormat::NumberFormat(int precision, TrailingZeros zeros) : precision(0), trailingZeros(zeros) {
    SetPrecision(precision);
}

void NumberFormat::SetPrecision(int digits) {
    CheckPrecision(digits);
    if (digits > 7) CPPFX_WARN("In NumberFormat: precision above 7 - floats hold about 7 significant digits, the rest is noise.");
    precision = digits;
}

int NumberFormat::GetPrecision() const { return precision; }
void NumberFormat::SetTrailingZeros(TrailingZeros mode) { trailingZeros = mode; }
NumberFormat::TrailingZeros NumberFormat::GetTrailingZeros() const { return trailingZeros; }

std::string NumberFormat::Format(float value) const {
    return Format(value, precision, trailingZeros);
}

std::string NumberFormat::FormatPercentage(float fraction) const {
    return Format(fraction * 100.0f) + "%";
}

std::string NumberFormat::Format(float value, int precision, TrailingZeros zeros) {
    CheckPrecision(precision);
    char buffer[64]; // FLT_MAX in fixed notation with 9 decimals is 50 characters
    auto [end, ec] = std::to_chars(buffer, buffer + sizeof(buffer), value, std::chars_format::fixed, precision);
    std::string text(buffer, end);

    if (text.front() == '-' && text.find_first_not_of("-0.") == std::string::npos) {
        text.erase(0, 1); // rounded to zero, so no minus
    }
    const size_t point = text.find('.');
    if (point == std::string::npos || zeros == TrailingZeros::KEEP) return text;

    const size_t lastDigit = text.find_last_not_of('0');
    if (lastDigit == point) {
        text.erase(point); // whole number: both trimming modes drop the decimals
    } else if (zeros == TrailingZeros::TRIM) {
        text.erase(lastDigit + 1);
    }
    return text;
}

float NumberFormat::Round(float value) const {
    return Round(value, precision);
}

float NumberFormat::Round(float value, int precision) {
    CheckPrecision(precision);
    if (!std::isfinite(value)) return value;
    const std::string text = Format(value, precision, TrailingZeros::KEEP);
    float result = value;
    std::from_chars(text.data(), text.data() + text.size(), result);
    return result;
}

void NumberFormat::CheckPrecision(int digits) {
    if (digits < 0 || digits > MAX_PRECISION) {
        throw std::out_of_range("In NumberFormat: Precision must be between 0 and 9.");
    }
}
