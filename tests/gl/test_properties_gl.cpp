#include "harness.hpp"
#include "mock_widgets.hpp"

#include <cstdlib>
#include <stdexcept>
#include <string>
#include <vector>

/**********************************************************************
 *  Properties and global setters with real fonts and real pixels.
 *
 *  Rules that need no window are in tests/test_property.cpp and
 *  tests/test_global_setters.cpp.
 **********************************************************************/

using namespace mocks;
using fx::GUI;

namespace {

std::string Asset(const std::string& name) {
    return std::string(CPPFX_TEST_ASSETS) + "/" + name;
}

const std::string FONT_A = "test_a.ttf";
const std::string FONT_B = "test_b.ttf";

bool DisplayAvailable() {
    if (std::getenv("CPPFX_TESTS_NO_WINDOW") != nullptr) return false;
#if defined(__linux__)
    return std::getenv("DISPLAY") != nullptr ||
           std::getenv("WAYLAND_DISPLAY") != nullptr;
#else
    return true;
#endif
}

struct WindowFixture {
    WindowFixture() {
        SetTraceLogLevel(LOG_NONE);
        InitWindow(400, 400, "CPPFX tests");
    }
    ~WindowFixture() {
        if (IsWindowReady()) CloseWindow();
    }
    bool ok() const { return IsWindowReady(); }
};

#define NEEDS_WINDOW(name)                                                     \
    if (!DisplayAvailable()) SKIP("no display");                               \
    WindowFixture name;                                                        \
    if (!name.ok()) SKIP("window could not be created")

/// What ended up on a white background.
struct Drawn {
    int ink = 0;           ///< pixels that aren't white
    Color darkest = WHITE; ///< smooth edges are paler than the real colour
};

template <typename F>
Drawn Look(F draw) {
    RenderTexture2D target = LoadRenderTexture(400, 400);
    BeginTextureMode(target);
    ClearBackground(WHITE);
    draw();
    EndTextureMode();
    Image image = LoadImageFromTexture(target.texture);
    Drawn out;
    const auto sum = [](Color c) { return int(c.r) + c.g + c.b; };
    for (int y = 0; y < image.height; ++y) {
        for (int x = 0; x < image.width; ++x) {
            const Color c = GetImageColor(image, x, y);
            if (sum(c) < 3 * 255) ++out.ink;
            if (sum(c) < sum(out.darkest)) out.darkest = c;
        }
    }
    UnloadImage(image);
    UnloadRenderTexture(target);
    return out;
}

/// Thin strokes are smoothed, so even their darkest pixel is only close to the real colour.
bool Is(Color a, Color b) {
    const auto close = [](int x, int y) { return x - y < 60 && y - x < 60; };
    return close(a.r, b.r) && close(a.g, b.g) && close(a.b, b.b);
}

/// Same shape? The palest edge pixels may round to white in one colour and not in another.
bool SameInk(const Drawn& a, const Drawn& b) {
    const int difference = a.ink > b.ink ? a.ink - b.ink : b.ink - a.ink;
    return difference * 20 < a.ink;
}

/// Borrows a font for the duration of a test.
struct RawFont {
    ::Font font;
    explicit RawFont(const std::string& name) : font(::LoadFontEx(Asset(name).c_str(), 32, nullptr, 0)) {}
    ~RawFont() { ::UnloadFont(font); }
    RawFont(const RawFont&) = delete;
};

/// Draws the same text in two colours.
class TwoColours : public fx::TextItem {
public:
    TwoColours() : Item("TwoColours"), TextItem("TwoColours") {
        SetDimensions(300.0f, 60.0f);
        SetText("Text");
    }
    bool tinted = false;
    void DrawMyself() const override {
        const fx::Alignment alignment(fx::Alignment::CENTRE);
        if (tinted) DrawAlignedText(alignment, GetText(), font, xAnchor, yAnchor, width, height, RED);
        else DrawAlignedText(alignment, GetText(), font, xAnchor, yAnchor, width, height);
    }
    void DoFocusAction(float) override {}
    static std::string GetClassID() { return "TwoColours"; }
};

unsigned int TextureID(const fx::Font& font) { return font.GetFont().texture.id; }

}

// --- comparing loaded fonts ---------------------------------------------------------

TEST(property_gl_compares_what_is_loaded) {
    NEEDS_WINDOW(window);
    fx::Font a, again, b, plain;
    a.LoadFont(Asset(FONT_A));
    again.LoadFont(Asset(FONT_A));
    b.LoadFont(Asset(FONT_B));

    CHECK(a == again); // same file, loaded twice
    CHECK(!a.IsSharingAtlas(again));
    CHECK(!(a == b));
    CHECK(!(a == plain));

    const fx::Font copy = a;
    CHECK(copy == a);
    CHECK(copy.IsSharingAtlas(a));
    CHECK(plain.IsSharingAtlas(fx::Font())); // raylib's default one
    CHECK(!plain.IsSharingAtlas(a));

    fx::Font warned = a;
    warned.WarnAboutMissingGlyphs("\xE4\xB8\x80"); // no such glyph
    CHECK(warned == a); // having warned about it is not a setting
}

TEST(property_gl_compares_borrowed_fonts) {
    NEEDS_WINDOW(window);
    RawFont raw(FONT_A), other(FONT_A);
    fx::Font a, b, c;
    a.SetFont(raw.font);
    b.SetFont(raw.font);
    c.SetFont(other.font);
    CHECK(a.IsSharingAtlas(b)); // both draw from raw
    CHECK(a == b);
    CHECK(!a.IsSharingAtlas(c));
    CHECK(!(a == c));
    const fx::Font copy = a;
    CHECK(copy == a);
}

TEST(property_gl_override_font_loads_by_itself) {
    NEEDS_WINDOW(window);
    GUI gui;
    auto* dropdown = gui.AddDropDown<std::string>("dd");
    auto& font = dropdown->header.font;
    font.LoadFont(Asset(FONT_A)); // wasn't set, now it is
    CHECK(font.IsOverridden());
    CHECK_EQ(font.GetLoadedPath(), Asset(FONT_A));
    std::string message;
    try {
        font.SetFontSize(-1.0f);
    } catch (const std::invalid_argument& e) {
        message = e.what();
    }
    CHECK_EQ(message, std::string("In DropDown dd in Font header.font: Negative font size."));

    dropdown->list.font = font;
    CHECK(dropdown->list.font == font);
    CHECK(dropdown->list.font.GetOverride().IsSharingAtlas(font.GetOverride()));
}

// --- tint -----------------------------------------------------------------------------

TEST(property_gl_tint_replaces_the_font_colour_once) {
    NEEDS_WINDOW(window);
    GUI gui;
    auto* item = gui.AddItem<TwoColours>("item");
    item->SetXY(20.0f, 20.0f);
    item->font.LoadFont(Asset(FONT_A));
    item->font.SetFontSize(40.0f);
    item->font.colour.SetColour(BLUE);
    const auto draw = [&] { item->DrawMyself(); };

    const Drawn blue = Look(draw);
    CHECK(blue.ink > 50);
    CHECK(Is(blue.darkest, BLUE));
    item->tinted = true; // the layout is remembered, the colour must not be
    CHECK(Is(Look(draw).darkest, RED));
    CHECK(SameInk(Look(draw), blue));
    item->tinted = false;
    CHECK(Is(Look(draw).darkest, BLUE));
}

// --- prompts ----------------------------------------------------------------------------

TEST(property_gl_prompt_uses_the_fields_font_in_its_own_colour) {
    NEEDS_WINDOW(window);
    GUI gui;
    auto* field = gui.AddTextField("field");
    field->SetXY(20.0f, 20.0f);
    field->SetDimensions(360.0f, 80.0f);
    field->colour.SetColour(WHITE);
    field->SetPromptText("Prompt");
    const auto draw = [&] { field->DrawMyself(); };

    const Drawn small = Look(draw);
    CHECK(small.ink > 0);
    CHECK(Is(small.darkest, GRAY));

    // follows the field's font, but not its colour
    fx::Font big(60.0f);
    big.LoadFont(Asset(FONT_A));
    big.colour.SetColour(BLUE);
    field->font = big;
    const Drawn large = Look(draw);
    CHECK(large.ink > small.ink);
    CHECK(Is(large.darkest, GRAY));

    field->promptColour.SetColour(RED);
    CHECK(SameInk(Look(draw), large));
    CHECK(Is(Look(draw).darkest, RED));

    // an own font changes the shape, still not the colour
    fx::Font own(30.0f);
    own.LoadFont(Asset(FONT_A));
    own.colour.SetColour(GREEN);
    field->promptFont.SetFont(own);
    CHECK(Look(draw).ink < large.ink);
    CHECK(Is(Look(draw).darkest, RED));

    field->promptFont.ClearOverride();
    CHECK(SameInk(Look(draw), large));

    // typed text is in the font's colour
    field->SetText("Typed");
    CHECK(Is(Look(draw).darkest, BLUE));
}

// --- global setters ---------------------------------------------------------------------

TEST(property_gl_global_raw_font_changes_only_the_typeface) {
    NEEDS_WINDOW(window);
    RawFont raw(FONT_A);
    {
        GUI gui;
        auto* label = gui.AddLabel("label");
        auto* spinner = gui.AddEditableSpinner("spinner");
        auto* dropdown = gui.AddDropDown<std::string>("dropdown");
        auto* chart = gui.AddPieChart("chart");
        label->font.SetFontSize(17.0f);
        label->font.SetSpacing(6.0f);
        label->font.colour.SetColour(RED);
        dropdown->list.font.SetFont(fx::Font(9.0f));

        gui.SetGlobalFont(raw.font);

        const unsigned int id = raw.font.texture.id;
        CHECK_EQ(TextureID(label->font), id);
        CHECK_EQ(TextureID(spinner->font), id);
        CHECK_EQ(TextureID(spinner->incrementButton.font), id);
        CHECK_EQ(TextureID(spinner->editArea.font), id);
        CHECK_EQ(TextureID(chart->font), id);
        CHECK_EQ(dropdown->list.font.GetFont().texture.id, id);
        CHECK(!dropdown->header.font.IsOverridden());

        CHECK_EQ(label->font.GetFontSize(), 17.0f);
        CHECK_EQ(label->font.GetSpacing(), 6.0f);
        CHECK(label->font.colour == fx::Colour(RED));
        CHECK_EQ(dropdown->list.font.GetFontSize(), 9.0f);
    }
    CHECK(::IsFontValid(raw.font)); // only borrowed, closing the GUI doesn't unload it
}

TEST(property_gl_global_font_shares_one_atlas) {
    NEEDS_WINDOW(window);
    GUI gui;
    auto* a = gui.AddLabel("a");
    auto* b = gui.AddLabel("b");
    {
        fx::Font font(30.0f);
        font.LoadFont(Asset(FONT_A));
        gui.SetGlobalFont(font);
        CHECK(a->font.IsSharingAtlas(font));
    } // the original is gone, the atlas isn't
    CHECK_EQ(a->font.GetShareCount(), 2L);
    CHECK(a->font.IsSharingAtlas(b->font));
    CHECK(a->font.MeasureTextWidth("Hello") > 0.0f);
    gui.SetGlobalFont(fx::Font());
    CHECK(a->font.IsDefaultFont());
}

TEST(property_gl_fitting_after_a_global_font_is_like_setting_it_first) {
    NEEDS_WINDOW(window);
    fx::Font font(19.0f);
    font.LoadFont(Asset(FONT_B));

    GUI gui;
    auto* first = gui.AddButton("first");
    first->font = font;
    first->SetText("Copy camera position");
    first->FitToText();

    auto* later = gui.AddButton("later");
    later->SetText("Copy camera position");
    later->FitToText();
    CHECK(later->GetWidth() != first->GetWidth());

    gui.SetGlobalFont(font);
    gui.GlobalFitToText();
    CHECK_NEAR(later->GetWidth(), first->GetWidth(), 0.001);
    CHECK_NEAR(later->GetHeight(), first->GetHeight(), 0.001);
}

TEST(property_gl_global_border_is_drawn) {
    NEEDS_WINDOW(window);
    GUI gui;
    auto* label = gui.AddLabel("label");
    label->SetXY(50.0f, 50.0f);
    label->SetDimensions(100.0f, 40.0f);
    const auto draw = [&] { label->DrawMyself(); };
    label->SetText("");
    CHECK_EQ(Look(draw).ink, 0);
    gui.SetGlobalBorder(5.0f, RED);
    CHECK_EQ(Look(draw).ink, 110 * 50 - 100 * 40); // 5 px outwards on every side
    CHECK(Is(Look(draw).darkest, RED));
}
