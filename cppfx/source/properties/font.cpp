#include "../../include/CPPFX/properties/font.hpp"
#include "../../include/CPPFX/macros.hpp"
#include <algorithm>  // for sort, unique, max
#include <cstddef>    // for size_t
#include <sstream>    // for ostringstream
#include <utility>    // for move

using namespace CPPFX;

// --- Font ---

void CPPFX::Font::SetFilePath(const std::string& path) {
    if (path.empty()) {
        CPPFX_THROW_PROPERTY(std::invalid_argument, "The file name is empty.");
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
        CPPFX_THROW_PROPERTY(std::runtime_error, "No file path set.");
    }
    LoadFont(filePath);
}

void CPPFX::Font::LoadFont(const std::string& fileName) {
    if (fileName.empty()) {
        CPPFX_THROW_PROPERTY(std::invalid_argument, "The file name is empty.");
    }
     if (!::FileExists(fileName.c_str())) {
        CPPFX_THROW_PROPERTY(std::runtime_error, "No file at " + fileName +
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
        CPPFX_THROW_PROPERTY(std::runtime_error, "Font at " + fileName +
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

const std::string& CPPFX::Font::GetLoadedPath() const {
    return loadedFrom;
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

bool CPPFX::Font::IsSharingAtlas(const Font& other) const {
    return Resolve().texture.id == other.Resolve().texture.id; // atlasID differs each time the same font is borrowed
}

void CPPFX::Font::SetFont(const ::Font& newFont) {
    if (!::IsFontValid(newFont)) {
        CPPFX_THROW_PROPERTY(std::invalid_argument, "New font was not loaded correctly.");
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

void CPPFX::Font::SetFontSize(float size) {
    if (size < 0.0f) {
        CPPFX_THROW_PROPERTY(std::invalid_argument, "Negative font size.");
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
        CPPFX_THROW_PROPERTY(std::invalid_argument, "Negative load size.");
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

void CPPFX::Font::SetCharset(Charset preset) {
    std::vector<int> cps;
    AppendPreset(cps, preset);
    NormaliseCharset(cps);
    codepoints = cps;
    ReloadIfLoaded();
}

void CPPFX::Font::SetCharset(const std::string& sampleText) {
    if (sampleText.empty()) {
        CPPFX_THROW_PROPERTY(std::invalid_argument, "The charset sample is empty.");
    }
    int count = 0;
    int* cps = ::LoadCodepoints(sampleText.c_str(), &count);
    std::vector<int> result(cps, cps + count);   // LoadCodepoints does not dedupe
    ::UnloadCodepoints(cps);

    NormaliseCharset(result);
    codepoints = result;
    ReloadIfLoaded();
}

void CPPFX::Font::SetCharset(const std::vector<int>& codepoints) {
    if (codepoints.empty()) {
        CPPFX_THROW_PROPERTY(std::invalid_argument, "The charset is empty.");
    }
    std::vector<int> result = codepoints;
    NormaliseCharset(result);
    this->codepoints = result;
    ReloadIfLoaded();
}

void CPPFX::Font::AddCharset(Charset preset) {
    if (codepoints.empty()) AppendPreset(codepoints, Charset::LATIN_EXTENDED);
    AppendPreset(codepoints, preset);
    NormaliseCharset(codepoints);
    ReloadIfLoaded();
}

void CPPFX::Font::AddCharset(const std::string& sampleText) {
    if (sampleText.empty()) {
        CPPFX_THROW_PROPERTY(std::invalid_argument, "The charset sample is empty.");
    }
    if (codepoints.empty()) AppendPreset(codepoints, Charset::LATIN_EXTENDED);
    int count = 0;
    int* cps = ::LoadCodepoints(sampleText.c_str(), &count);
    codepoints.insert(codepoints.end(), cps, cps + count);
    ::UnloadCodepoints(cps);

    NormaliseCharset(codepoints);
    ReloadIfLoaded();
}

std::vector<int> CPPFX::Font::GetCharset() const {
    return codepoints;
}

void CPPFX::Font::ClearCharset() {
    SetCharset(Charset::LATIN_EXTENDED);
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

void CPPFX::Font::DrawText(const std::string& text, float x, float y) const {
    DrawText(text, x, y, colour.GetColour());
}

void CPPFX::Font::DrawText(const std::string& text, Vector2 position) const {
    DrawText(text, position.x, position.y, colour.GetColour());
}

void CPPFX::Font::DrawText(const std::string& text, float x, float y,
                           Color tint) const {
    const ::Font f = Resolve();
    if (!IsDrawable(f)) return;   // no GL context yet, nothing to draw with
    ApplyLineSpacing();
    ::DrawTextEx(f, text.c_str(), Vector2{x, y}, fontSize, GetSpacing(), tint);
}

void CPPFX::Font::DrawText(const std::string& text, Vector2 position, Color tint) const {
    DrawText(text, position.x, position.y, tint);
}

void CPPFX::Font::DrawTextPro(const std::string& text, Vector2 position,
                              Vector2 origin, float rotation) const {
    const ::Font f = Resolve();
    if (!IsDrawable(f)) return;
    ApplyLineSpacing();
    ::DrawTextPro(f, text.c_str(), position, origin, rotation,
                  fontSize, GetSpacing(), colour.GetColour());
}

void CPPFX::Font::DrawTextAt(const std::string& text, Vector2 inkTopLeft) const {
    DrawTextAt(text, inkTopLeft, colour.GetColour());
}

void CPPFX::Font::DrawTextAt(const std::string& text, Vector2 inkTopLeft,
                             Color tint) const {
    // caller gave us where the ink goes; DrawTextEx wants the line box top
    DrawText(text, inkTopLeft.x, inkTopLeft.y - GetCapOffset(), tint);
}

void CPPFX::Font::DrawAligned(const std::string& text, const Alignment& alignment,
                              float x, float y, float width, float height) const {
    DrawAligned(text, alignment, x, y, width, height, colour.GetColour());
}

void CPPFX::Font::DrawAligned(const std::string& text, const Alignment& alignment,
                              float x, float y, float width, float height,
                              Color tint) const {
    const Vector2 ink = GetInkSize(text);
    DrawTextAt(text, alignment.GetAlignedXY(x, y, width, height, ink.x, ink.y), tint);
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

float CPPFX::Font::GetInkHeight(const std::string& text) const {
    const float lineBox = MeasureTextHeight(text);
    if (lineBox <= 0.0f) return 0.0f;
    // the line box is fontSize tall, the ink in it is capHeight - drop the rest
    return lineBox - (fontSize - GetCapHeight());
}

Vector2 CPPFX::Font::GetInkSize(const std::string& text) const {
    return Vector2{ MeasureTextWidth(text), GetInkHeight(text) };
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

CPPFX::Font::LayoutKey CPPFX::Font::GetLayoutKey() const {
    return LayoutKey{atlasID, fontSize, GetSpacing(), lineSpacing, IsDrawable(Resolve())};
}

bool CPPFX::Font::IsDrawable(const ::Font& f) {
    return f.texture.id != 0 && ::IsFontValid(f);   // atlas on the GPU, glyphs in RAM
}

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

void CPPFX::Font::GetProperties(std::vector<Property*>& out) {
    Property::GetProperties(out);
    out.push_back(&colour);
}

bool CPPFX::Font::operator==(const Font& other) const {
    const bool sameLoaded = IsSharingAtlas(other) || (!loadedFrom.empty() && loadedFrom == other.loadedFrom);
    return sameLoaded && filePath == other.filePath && fontSize == other.fontSize && spacing == other.spacing
        && lineSpacing == other.lineSpacing && loadSize == other.loadSize && codepoints == other.codepoints
        && colour == other.colour;
}

::Font CPPFX::Font::Resolve() const {
    return font ? *font : ::GetFontDefault();
}

float CPPFX::Font::GetScaleFactor() const {
    const ::Font f = Resolve();
    return (f.baseSize > 0) ? (fontSize / static_cast<float>(f.baseSize)) : 1.0f;
}

void CPPFX::Font::ApplyLineSpacing() const {
    // raylib keeps this in a global, so never assume it survived another widget
    ::SetTextLineSpacing(static_cast<int>(lineSpacing));
}

void CPPFX::Font::ReloadIfLoaded() {
    if (font && !loadedFrom.empty()) {
        LoadFont(std::string(loadedFrom));   // copy: LoadFont reassigns loadedFrom
    }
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

int CPPFX::Font::SafeGlyphIndex(const ::Font& f, int codepoint) {
    if (!IsDrawable(f)) return -1;
    const int i = ::GetGlyphIndex(f, codepoint);   // returns 0 on a bad font
    return (i >= 0 && i < f.glyphCount) ? i : -1;
}

unsigned long long CPPFX::Font::NextAtlasID() {
    static unsigned long long last = 0;
    return ++last;
}

// --- OverrideFont ---

OverrideFont& OverrideFont::operator=(const OverrideFont& other) {
    if (!other.font) {
        font.reset();
        return *this;
    }
    SetFont(*other.font);
    return *this;
}

bool OverrideFont::IsOverridden() const    { return font.has_value(); }
CPPFX::Font OverrideFont::GetOverride() const { return Checked(__func__); }
void OverrideFont::ClearOverride()        { font.reset(); }
const CPPFX::Font& OverrideFont::GetOr(const CPPFX::Font& fallback) const { return font ? *font : fallback; }

void OverrideFont::SetFont(const Font& f) {
    if (!font) font.emplace(owner, ID);
    *font = f;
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
        SetFont(tempFont);
    } else {
        Checked(__func__).LoadFont(fileName);
    }
}

void OverrideFont::UnloadFont()                         { Checked(__func__).UnloadFont(); }

const std::string& OverrideFont::GetLoadedPath() const { return Checked(__func__).GetLoadedPath(); }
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
void OverrideFont::SetCharset(const std::string& s)     { Checked(__func__).SetCharset(s); }
void OverrideFont::SetCharset(const std::vector<int>& c){ Checked(__func__).SetCharset(c); }
void OverrideFont::AddCharset(Font::Charset preset)     { Checked(__func__).AddCharset(preset); }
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

void OverrideFont::DrawTextAt(const std::string& text, Vector2 inkTopLeft) const {
    Checked(__func__).DrawTextAt(text, inkTopLeft);
}

void OverrideFont::DrawTextAt(const std::string& text, Vector2 inkTopLeft, Color tint) const {
    Checked(__func__).DrawTextAt(text, inkTopLeft, tint);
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

Vector2 OverrideFont::MeasureText(const std::string& text) const     { return Checked(__func__).MeasureText(text); }
float OverrideFont::MeasureTextWidth(const std::string& text) const  { return Checked(__func__).MeasureTextWidth(text); }
float OverrideFont::MeasureTextHeight(const std::string& text) const { return Checked(__func__).MeasureTextHeight(text); }

float OverrideFont::GetInkHeight(const std::string& text) const { return Checked(__func__).GetInkHeight(text); }
Vector2 OverrideFont::GetInkSize(const std::string& text) const { return Checked(__func__).GetInkSize(text); }

float OverrideFont::GetCapHeight() const                { return Checked(__func__).GetCapHeight(); }
float OverrideFont::GetCapOffset() const                { return Checked(__func__).GetCapOffset(); }

float OverrideFont::GetVerticalCentreOffset(float boxHeight) const {
    return Checked(__func__).GetVerticalCentreOffset(boxHeight);
}

std::string OverrideFont::Truncate(const std::string& text, float maxWidth) const {
    return Checked(__func__).Truncate(text, maxWidth);
}

bool OverrideFont::operator==(const OverrideFont& other) const {
    if (!font || !other.font) return !font && !other.font;
    return *font == *other.font;
}

CPPFX::Font& OverrideFont::Checked(const char* func) {
    if (!font) CPPFX_THROW_PROPERTY(std::logic_error, std::string(func) + ": font not set");
    return *font;
}

const CPPFX::Font& OverrideFont::Checked(const char* func) const {
    if (!font) CPPFX_THROW_PROPERTY(std::logic_error, std::string(func) + ": font not set");
    return *font;
}
