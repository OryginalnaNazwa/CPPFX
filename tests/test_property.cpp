#include "harness.hpp"
#include "mock_widgets.hpp"

#include <functional>
#include <limits>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

/**********************************************************************
 *  Tests for what all properties have in common: owners, names, error
 *  messages, copying, comparing, and being registered in widgets.
 *
 *  No window needed. Loaded fonts are in tests/gl/test_font_gl.cpp.
 **********************************************************************/

using namespace mocks;
using fx::GUI;

namespace {

/// Message of the exception, or "" if there was none.
template <typename F>
std::string Error(F action) {
    try {
        action();
    } catch (const std::exception& e) {
        return e.what();
    }
    return "";
}

/// "a b c"
std::string Names(const std::vector<fx::Property*>& properties) {
    std::string out;
    for (const auto* property : properties) out += (out.empty() ? "" : " ") + property->GetID();
    return out;
}

std::string PropertyNames(fx::Item* item) {
    std::vector<fx::Property*> properties;
    item->GetProperties(properties);
    return Names(properties);
}

std::string PropertyNames(fx::Property& property) {
    std::vector<fx::Property*> properties;
    property.GetProperties(properties);
    return Names(properties);
}

std::string PartNames(fx::Item* item) {
    std::vector<fx::Item*> parts;
    item->GetParts(parts);
    std::string out;
    for (const auto* part : parts) out += (out.empty() ? "" : " ") + part->GetID();
    return out;
}

/// Properties of the item with everything inside them, without its parts.
std::vector<fx::Property*> Walk(fx::Item* item) {
    std::vector<fx::Property*> all;
    item->GetProperties(all);
    for (size_t i = 0; i < all.size(); ++i) all[i]->GetProperties(all);
    return all;
}

/// One of everything the GUI can make.
std::vector<fx::Item*> AddEveryWidget(GUI& gui) {
    auto* group = gui.AddRadioGroup("RadioGroup");
    group->AddButton("first");
    group->AddButton("second");
    return {
        group, gui.AddAnchorPane("AnchorPane"), gui.AddButton("Button"), gui.AddCheckBox("CheckBox"),
        gui.AddCircle("Circle"), gui.AddComboBox("ComboBox"), gui.AddDropDown<std::string>("DropDown"),
        gui.AddDropDown<int>("DropDownInt"), gui.AddEditableSpinner("EditableSpinner"), gui.AddHBox("HBox"),
        gui.AddLabel("Label"), gui.AddLine("Line"), gui.AddList<std::string>("List"),
        gui.AddNumericField("NumericField"), gui.AddPasswordField("PasswordField"), gui.AddPieChart("PieChart"),
        gui.AddPressedButton("PressedButton"), gui.AddProgressBar("ProgressBar"),
        gui.AddProgressIndicator("ProgressIndicator"), gui.AddRadioButton("RadioButton"),
        gui.AddRectangle("Rectangle"), gui.AddSearchableDropDown("SearchableDropDown"), gui.AddSlider("Slider"),
        gui.AddSpinner("Spinner"), gui.AddSprite("Sprite"), gui.AddSquare("Square"), gui.AddTextField("TextField"),
        gui.AddVBox("VBox"), gui.AddWorkspace("Workspace"),
    };
}

/// What copying and assigning must do to owners and names of every property.
/// `changed` has settings different from the default ones.
template <typename P>
void CheckOwnerRules(const P& changed) {
    MockWidget mine, theirs;

    P plain;
    CHECK(plain.GetOwner() == nullptr);
    CHECK_EQ(plain.GetID(), std::string(""));

    P owned(&mine, "mine");
    CHECK(owned.GetOwner() == &mine);
    CHECK_EQ(owned.GetID(), std::string("mine"));
    CHECK(owned == plain); // owner and name are not settings
    CHECK(!(owned == changed));

    // assignment: their settings, my owner and name
    P other(&theirs, "theirs");
    other = changed;
    owned = other;
    CHECK(owned == changed);
    CHECK(owned.GetOwner() == &mine);
    CHECK_EQ(owned.GetID(), std::string("mine"));
    CHECK(other.GetOwner() == &theirs);

    // the same from a temporary, and back to defaults
    owned = P();
    CHECK(owned == plain);
    CHECK(owned.GetOwner() == &mine);
    CHECK_EQ(owned.GetID(), std::string("mine"));

    // a copy belongs to nobody, but is still called the same
    P copy(other);
    CHECK(copy == changed);
    CHECK(copy.GetOwner() == nullptr);
    CHECK_EQ(copy.GetID(), std::string("theirs"));
    P moved(std::move(copy));
    CHECK(moved == changed);
    CHECK(moved.GetOwner() == nullptr);

    // onto itself
    P& alias = other;
    other = alias;
    CHECK(other == changed);
    CHECK(other.GetOwner() == &theirs);

    // swapping swaps settings only
    std::swap(owned, other);
    CHECK(owned == changed);
    CHECK(other == plain);
    CHECK(owned.GetOwner() == &mine);
    CHECK(other.GetOwner() == &theirs);
    CHECK_EQ(owned.GetID(), std::string("mine"));

    owned.SetID("renamed");
    CHECK_EQ(owned.GetID(), std::string("renamed"));
}

/// Every change must make the property different, and undoing it equal again.
template <typename P>
void CheckComparison(const P& base, const std::vector<std::function<void(P&)>>& changes) {
    CHECK(base == base);
    for (const auto& change : changes) {
        P different = base;
        CHECK(different == base);
        change(different);
        CHECK(!(different == base));
        CHECK(!(base == different));
        different = base;
        CHECK(different == base);
    }
}

/// Has a value and nothing else, no bounds.
class PlainValue : public virtual fx::Item, public virtual fx::NumericValue {
public:
    PlainValue() : Item("PlainValue") {}
    void DrawMyself() const override {}
    void DoFocusAction(float) override {}
    static std::string GetClassID() { return "PlainValue"; }
};

void Draw(const fx::Border&, float, float, float, float) {}
void DrawOtherwise(const fx::Border&, float, float, float, float) {}
void Nothing() {}
void NothingElse() {}

template <typename P>
constexpr bool comparable = requires(const P& a, const P& b) { a == b; };

// Properties never compare through the base: it would always be true or always false.
static_assert(!comparable<fx::Property>);
static_assert(comparable<fx::Font> && comparable<fx::Border> && comparable<fx::Callback>);

// label->font = otherLabel; must not compile
static_assert(!std::is_convertible_v<fx::Item*, fx::Font>);
static_assert(!std::is_convertible_v<fx::Item*, fx::Border>);
static_assert(!std::is_convertible_v<fx::Item*, fx::Colour>);
static_assert(!std::is_convertible_v<fx::Item*, fx::Alignment>);
static_assert(!std::is_convertible_v<fx::Item*, fx::NumberFormat>);
static_assert(!std::is_convertible_v<fx::Item*, fx::OverrideFont>);
static_assert(!std::is_convertible_v<fx::Item*, fx::OverrideColour>);
static_assert(!std::is_convertible_v<fx::Item*, fx::Callback>);
static_assert(std::is_convertible_v<Color, fx::Colour>); // label->colour = RED; must

}

// --- owners and names -----------------------------------------------------------

TEST(property_owner_rules_colour) { CheckOwnerRules(fx::Colour(RED)); }

TEST(property_owner_rules_font) { CheckOwnerRules(fx::Font(33.0f)); }

TEST(property_owner_rules_border) {
    fx::Border border;
    border.SetThickness(3.0f);
    CheckOwnerRules(border);
}

TEST(property_owner_rules_alignment) { CheckOwnerRules(fx::Alignment(fx::Alignment::BOTTOM_RIGHT)); }

TEST(property_owner_rules_number_format) { CheckOwnerRules(fx::NumberFormat(5, fx::NumberFormat::KEEP)); }

TEST(property_owner_rules_override_colour) {
    fx::OverrideColour colour;
    colour.SetColour(RED);
    CheckOwnerRules(colour);
}

TEST(property_owner_rules_override_font) {
    fx::OverrideFont font;
    font.SetFont(fx::Font(33.0f));
    CheckOwnerRules(font);
}

TEST(property_owner_rules_callback) {
    fx::Callback callback;
    callback.Set(Nothing);
    CheckOwnerRules(callback);
}

TEST(property_accepts_nullptr_as_the_owner) {
    CHECK(fx::Alignment(nullptr).GetOwner() == nullptr); // not a string literal
    CHECK(fx::Alignment(nullptr) == fx::Alignment());
    CHECK(fx::Font(nullptr).GetOwner() == nullptr);
    CHECK(fx::Border(nullptr).GetOwner() == nullptr);
    CHECK(fx::Colour(nullptr).GetOwner() == nullptr);
    CHECK(fx::NumberFormat(nullptr).GetOwner() == nullptr);
    CHECK_EQ(fx::NumberFormat(0).GetPrecision(), 0); // and 0 is still a precision
}

TEST(property_assigned_in_a_widget_keeps_its_place) {
    GUI gui;
    auto* label = gui.AddLabel("label");
    auto* other = gui.AddLabel("other");

    label->colour = RED;
    label->font = other->font;
    label->border = fx::Border();
    label->alignment = fx::Alignment::LEFT;

    CHECK_EQ(PropertyNames(label), std::string("colour hoveredColour border font alignment"));
    for (const auto* property : Walk(label)) CHECK(property->GetOwner() == label);
    CHECK_EQ(label->font.colour.GetID(), std::string("font.colour"));
}

TEST(property_nested_settings_copy_between_widgets) {
    GUI gui;
    auto* from = gui.AddDropDown<std::string>("from");
    auto* to = gui.AddDropDown<std::string>("to");
    from->header.colour.SetColour(RED);
    from->header.font.SetFont(fx::Font(12.0f));
    from->header.border.SetThickness(4.0f);
    from->header.SetDividerThickness(2.0f);

    CHECK(!(to->header == from->header));
    to->header = from->header;
    CHECK(to->header == from->header);

    for (const auto* property : Walk(to)) CHECK(property->GetOwner() == to);
    CHECK_EQ(Error([&] { to->header.font.SetFontSize(-1.0f); }),
             std::string("In DropDown to in Font header.font: Negative font size."));
}

TEST(property_copy_of_nested_settings_outlives_the_widget) {
    auto gui = std::make_unique<GUI>();
    auto sweep = gui->AddProgressBar("bar")->sweep;
    auto header = gui->AddDropDown<std::string>("dropdown")->header;
    gui.reset();

    CHECK(sweep.GetOwner() == nullptr);
    CHECK(header.border.GetOwner() == nullptr);
    CHECK_EQ(Error([&] { sweep.SetLength(2.0f); }),
             std::string("In Sweep sweep: Sweep length outside (0, 1] - cannot set it."));
    CHECK_EQ(Error([&] { header.border.SetThickness(-1.0f); }),
             std::string("In Border header.border: Negative thickness."));
}

// --- overrides --------------------------------------------------------------------

TEST(override_font_passes_its_owner_and_name_inside) {
    MockWidget widget;
    fx::OverrideFont font(&widget, "titleFont");
    font.SetFont(fx::Font(20.0f));
    CHECK_EQ(Error([&] { font.SetFontSize(-1.0f); }),
             std::string("In MockWidget in Font titleFont: Negative font size."));

    font.ClearOverride();
    fx::OverrideFont source;
    source.SetFont(fx::Font(30.0f));
    font = source; // creates the font inside again
    CHECK_EQ(font.GetFontSize(), 30.0f);
    CHECK_EQ(Error([&] { font.SetFontSize(-1.0f); }),
             std::string("In MockWidget in Font titleFont: Negative font size."));
}

TEST(override_colour_passes_its_owner_and_name_inside) {
    MockWidget widget;
    fx::OverrideColour colour(&widget, "titleColour");
    const std::string expected =
        "In MockWidget in Colour titleColour: Lerping failed: parameter q is not a channel {r, g, b, a}.";

    colour.SetColour(RED);
    CHECK_EQ(Error([&] { colour.LerpTo('q', 1, 0.5f); }), expected);
    colour.ClearOverride();
    colour.SetColour("RED");
    CHECK_EQ(Error([&] { colour.LerpTo('q', 1, 0.5f); }), expected);
    colour.ClearOverride();
    fx::OverrideColour source;
    source.SetColour(BLUE);
    colour = source;
    CHECK_EQ(Error([&] { colour.LerpTo('q', 1, 0.5f); }), expected);
}

TEST(override_assigned_from_an_unset_one_is_unset) {
    fx::OverrideFont font;
    font.SetFont(fx::Font(20.0f));
    font = fx::OverrideFont();
    CHECK(!font.IsOverridden());

    fx::OverrideColour colour;
    colour.SetColour(RED);
    colour = fx::OverrideColour();
    CHECK(!colour.IsOverridden());
}

TEST(override_stays_as_it_was_when_setting_fails) {
    fx::OverrideColour colour;
    CHECK_THROWS_AS(colour.SetColour("not a colour"), std::out_of_range);
    CHECK_THROWS_AS(colour.SetColour(""), std::invalid_argument);
    CHECK(!colour.IsOverridden());
    colour.SetColour(RED);
    CHECK_THROWS_AS(colour.SetColour("not a colour"), std::out_of_range);
    CHECK_EQ(colour.GetColourString(), std::string("RED"));

    fx::OverrideFont font;
    CHECK(!Error([&] { font.LoadFont("no such file.ttf"); }).empty());
    CHECK(!font.IsOverridden());
}

TEST(override_font_get_or) {
    const fx::Font fallback(12.0f);
    fx::OverrideFont font;
    CHECK(&font.GetOr(fallback) == &fallback); // no copy
    font.SetFont(fx::Font(40.0f));
    CHECK_EQ(font.GetOr(fallback).GetFontSize(), 40.0f);
    CHECK(&font.GetOr(fallback) == &font.GetOr(fallback));
    font.ClearOverride();
    CHECK(&font.GetOr(fallback) == &fallback);
}

// --- comparing ----------------------------------------------------------------------

TEST(property_compares_font) {
    CheckComparison<fx::Font>(fx::Font(20.0f), {
        [](fx::Font& f) { f.SetFontSize(21.0f); },
        [](fx::Font& f) { f.SetSpacing(4.0f); },
        [](fx::Font& f) { f.SetLineSpacing(4.0f); },
        [](fx::Font& f) { f.SetLoadSize(64); },
        [](fx::Font& f) { f.SetCharset(fx::Font::Charset::ASCII); },
        [](fx::Font& f) { f.SetFilePath("a.ttf"); },
        [](fx::Font& f) { f.colour.SetColour(RED); },
    });
}

TEST(property_compares_border) {
    fx::Border base;
    base.SetThickness(2.0f);
    base.SetDrawingMethod(Draw);
    CheckComparison<fx::Border>(base, {
        [](fx::Border& b) { b.SetThickness(3.0f); },
        [](fx::Border& b) { b.colour.SetColour(RED); },
        [](fx::Border& b) { b.RemoveDrawingMethod(); },
        [](fx::Border& b) { b.SetDrawingMethod(DrawOtherwise); },
        [](fx::Border& b) { b.SetDrawingMethod([](const fx::Border&, float, float, float, float) {}); },
    });
}

TEST(property_compares_number_format) {
    CheckComparison<fx::NumberFormat>(fx::NumberFormat(2, fx::NumberFormat::TRIM), {
        [](fx::NumberFormat& f) { f.SetPrecision(3); },
        [](fx::NumberFormat& f) { f.SetTrailingZeros(fx::NumberFormat::KEEP); },
    });
}

TEST(property_compares_alignment) {
    CheckComparison<fx::Alignment>(fx::Alignment(fx::Alignment::CENTRE), {
        [](fx::Alignment& a) { a.SetAlignment(fx::Alignment::LEFT); },
        [](fx::Alignment& a) { a.SetAlignment("TOP"); },
    });
}

TEST(property_compares_overrides) {
    fx::OverrideFont font;
    font.SetFont(fx::Font(20.0f));
    CheckComparison<fx::OverrideFont>(font, {
        [](fx::OverrideFont& f) { f.SetFontSize(21.0f); },
        [](fx::OverrideFont& f) { f.ClearOverride(); },
    });
    CheckComparison<fx::OverrideFont>(fx::OverrideFont(), {
        [](fx::OverrideFont& f) { f.SetFont(fx::Font()); }, // set to the default is not unset
    });
    fx::OverrideColour colour;
    colour.SetColour(RED);
    CheckComparison<fx::OverrideColour>(colour, {
        [](fx::OverrideColour& c) { c.SetColour(BLUE); },
        [](fx::OverrideColour& c) { c.ClearOverride(); },
    });
}

TEST(property_compares_functions_as_far_as_possible) {
    fx::Callback a, b;
    CHECK(a == b); // both empty
    a.Set(Nothing);
    CHECK(!(a == b));
    CHECK(!(b == a));
    b.Set(Nothing);
    CHECK(a == b);
    b.Set(NothingElse);
    CHECK(!(a == b));

    int captured = 0;
    const auto lambda = [&captured]() { ++captured; };
    a.Set(lambda);
    CHECK(!(a == b)); // a lambda and a function
    b.Set(lambda);
    CHECK(a == b);
    b.Set([&captured]() { ++captured; }); // looks the same, is another one
    CHECK(!(a == b));
    CHECK_EQ(captured, 0);

    b.Set(lambda);
    b.Arm();
    CHECK(a == b); // being armed is not a setting
}

TEST(property_compares_nested_settings) {
    GUI gui;
    auto* a = gui.AddProgressBar("a");
    auto* b = gui.AddProgressBar("b");
    CheckComparison<decltype(a->sweep)>(a->sweep, {
        [](auto& s) { s.SetLength(0.9f); },
        [](auto& s) { s.SetPassDuration(9.0f); },
        [](auto& s) { s.SetMotion(fx::ProgressBar::Sweep::BOUNCE); },
    });
    CHECK(a->sweep == b->sweep);

    auto* c = gui.AddProgressIndicator("c");
    CheckComparison<decltype(c->dots)>(c->dots, {
        [](auto& d) { d.SetCount(5); },
        [](auto& d) { d.SetSize(0.3f); },
        [](auto& d) { d.SetTrailLength(2); },
        [](auto& d) { d.SetMinimumAlpha(0.77f); },
        [](auto& d) { d.SetRevolutionDuration(9.0f); },
    });
    CheckComparison<decltype(c->arc)>(c->arc, {
        [](auto& r) { r.SetLength(45.0f); },
        [](auto& r) { r.SetThickness(0.9f); },
        [](auto& r) { r.SetRevolutionDuration(9.0f); },
    });
    CheckComparison<decltype(c->ring)>(c->ring, {[](auto& r) { r.SetThickness(0.9f); }});

    auto* d = gui.AddDropDown<std::string>("d");
    CheckComparison<decltype(d->header)>(d->header, {
        [](auto& h) { h.colour.SetColour(RED); },
        [](auto& h) { h.dividerColour.SetColour(RED); },
        [](auto& h) { h.border.SetThickness(9.0f); },
        [](auto& h) { h.font.SetFont(fx::Font()); },
        [](auto& h) { h.hoveredColour.SetColour(RED); },
        [](auto& h) { h.SetDividerThickness(1.5f); },
        [](auto& h) { h.SetHoverBlendFactor(0.1f); },
    });
    CheckComparison<decltype(d->list)>(d->list, {
        [](auto& l) { l.colour.SetColour(RED); },
        [](auto& l) { l.dividerColour.SetColour(RED); },
        [](auto& l) { l.border.SetThickness(9.0f); },
        [](auto& l) { l.font.SetFont(fx::Font()); },
        [](auto& l) { l.hoveredColour.SetColour(RED); },
        [](auto& l) { l.SetDividerThickness(1.5f); },
        [](auto& l) { l.SetItemInListHeight(77.0f); },
        [](auto& l) { l.SetHoverBlendFactor(0.1f); },
    });
}

// --- registration ---------------------------------------------------------------------

TEST(registry_lists_properties_of_every_widget) {
    GUI gui;
    const std::string item = "colour hoveredColour border";
    CHECK_EQ(PropertyNames(gui.AddAnchorPane()), item + " alignment");
    CHECK_EQ(PropertyNames(gui.AddButton()), item + " font pressedColour");
    CHECK_EQ(PropertyNames(gui.AddCheckBox()), item + " font pressedColour clickBorder alignment");
    CHECK_EQ(PropertyNames(gui.AddCircle()), item);
    CHECK_EQ(PropertyNames(gui.AddComboBox()), item + " font header list");
    CHECK_EQ(PropertyNames(gui.AddDropDown<int>()), item + " font header list");
    CHECK_EQ(PropertyNames(gui.AddEditableSpinner()), item + " numberFormat font showBorder");
    CHECK_EQ(PropertyNames(gui.AddHBox()), item + " alignment");
    CHECK_EQ(PropertyNames(gui.AddLabel()), item + " font alignment");
    CHECK_EQ(PropertyNames(gui.AddLine()), item);
    CHECK_EQ(PropertyNames(gui.AddList<int>()), item + " font");
    CHECK_EQ(PropertyNames(gui.AddNumericField()), item + " font promptFont promptColour numberFormat");
    CHECK_EQ(PropertyNames(gui.AddPasswordField()), item + " font promptFont promptColour");
    CHECK_EQ(PropertyNames(gui.AddPieChart()), item + " font");
    CHECK_EQ(PropertyNames(gui.AddPressedButton()), item + " font pressedColour");
    CHECK_EQ(PropertyNames(gui.AddProgressBar()), item + " font barColour sweep");
    CHECK_EQ(PropertyNames(gui.AddProgressIndicator()), item + " font trackColour dots arc ring");
    CHECK_EQ(PropertyNames(gui.AddRadioButton()), item + " font pressedColour clickBorder alignment");
    CHECK_EQ(PropertyNames(gui.AddRadioGroup()), item);
    CHECK_EQ(PropertyNames(gui.AddRectangle()), item);
    CHECK_EQ(PropertyNames(gui.AddSearchableDropDown()), item + " font header list");
    CHECK_EQ(PropertyNames(gui.AddSlider()), item + " numberFormat barColour smallerCircleColour");
    CHECK_EQ(PropertyNames(gui.AddSpinner()), item + " numberFormat font showBorder");
    CHECK_EQ(PropertyNames(gui.AddSprite()), item);
    CHECK_EQ(PropertyNames(gui.AddSquare()), item);
    CHECK_EQ(PropertyNames(gui.AddTextField()), item + " font promptFont promptColour");
    CHECK_EQ(PropertyNames(gui.AddVBox()), item + " alignment");
    CHECK_EQ(PropertyNames(gui.AddWorkspace()), item + " alignment");
    CHECK_EQ(PropertyNames(gui.AddItem<MinimalWidget>()), item); // custom ones get the basics for free
}

TEST(registry_lists_parts_of_every_composite) {
    GUI gui;
    CHECK_EQ(PartNames(gui.AddSpinner()), std::string("incrementButton decrementButton"));
    CHECK_EQ(PartNames(gui.AddEditableSpinner()), std::string("incrementButton decrementButton editArea"));
    CHECK_EQ(PartNames(gui.AddComboBox()), std::string("addArea"));
    CHECK_EQ(PartNames(gui.AddSearchableDropDown()), std::string("searchArea"));
    CHECK_EQ(PartNames(gui.AddDropDown<std::string>()), std::string(""));
    CHECK_EQ(PartNames(gui.AddTextField()), std::string(""));

    auto* box = gui.AddVBox();
    box->AddItem(gui.AddLabel());
    CHECK_EQ(PartNames(box), std::string("")); // children are items of their own, not parts
}

TEST(registry_follows_radio_buttons) {
    GUI gui;
    auto* group = gui.AddRadioGroup("group");
    CHECK_EQ(PartNames(group), std::string(""));
    group->AddButton("a");
    group->AddButton("b");
    group->AddButton("c");
    CHECK_EQ(PartNames(group), std::string("a b c"));
    group->RemoveButton("b");
    CHECK_EQ(PartNames(group), std::string("a c"));
    group->ChangeButtonLabel("a", "z");
    CHECK_EQ(PartNames(group), std::string("z c"));

    std::vector<fx::Item*> parts;
    group->GetParts(parts);
    for (auto* part : parts) CHECK_EQ(part->GetFxID(), std::string("EmbeddedCheckBox"));
}

TEST(registry_lists_properties_inside_properties) {
    GUI gui;
    auto* dropdown = gui.AddDropDown<std::string>();
    CHECK_EQ(PropertyNames(dropdown->font), std::string("font.colour"));
    CHECK_EQ(PropertyNames(dropdown->border), std::string("border.colour"));
    CHECK_EQ(PropertyNames(dropdown->header),
             std::string("header.colour header.dividerColour header.border header.font header.hoveredColour"));
    CHECK_EQ(PropertyNames(dropdown->list),
             std::string("list.colour list.dividerColour list.border list.font list.hoveredColour"));
    CHECK_EQ(PropertyNames(dropdown->colour), std::string(""));

    // an override is the font, it doesn't hold one
    CHECK_EQ(PropertyNames(dropdown->header.font), std::string(""));
    dropdown->header.font.SetFont(fx::Font());
    CHECK_EQ(PropertyNames(dropdown->header.font), std::string(""));

    fx::Font standalone;
    CHECK_EQ(PropertyNames(standalone), std::string("colour"));
}

TEST(registry_owners_and_names_are_right_everywhere) {
    GUI gui;
    std::vector<fx::Item*> items = AddEveryWidget(gui);
    for (size_t i = 0; i < items.size(); ++i) items[i]->GetParts(items); // parts too

    for (auto* item : items) {
        CHECK(!item->GetID().empty());
        std::set<fx::Property*> seen;
        std::set<std::string> names;
        for (auto* property : Walk(item)) {
            CHECK(property->GetOwner() == item);
            CHECK(!property->GetFxID().empty());
            CHECK(!property->GetID().empty());
            CHECK(seen.insert(property).second); // nothing is listed twice
            CHECK(names.insert(property->GetID()).second);
        }
    }
}

// --- error messages ---------------------------------------------------------------------

TEST(errors_say_where_they_happened) {
    GUI gui;
    auto* label = gui.AddLabel("lbl");
    auto* dropdown = gui.AddDropDown<std::string>("dd");
    auto* spinner = gui.AddEditableSpinner("es");
    auto* combo = gui.AddComboBox("cb");
    auto* indicator = gui.AddProgressIndicator("pi");

    // the item itself
    CHECK_EQ(Error([&] { label->SetWidth(-5.0f); }), std::string("In Label lbl: Negative width."));
    // its property
    CHECK_EQ(Error([&] { label->font.SetFontSize(-1.0f); }), std::string("In Label lbl in Font font: Negative font size."));
    CHECK_EQ(Error([&] { label->border.SetThickness(-1.0f); }), std::string("In Label lbl in Border border: Negative thickness."));
    // a property inside a property
    CHECK_EQ(Error([&] { label->font.colour.LerpTo('x', 0, 0.5f); }),
             std::string("In Label lbl in Colour font.colour: Lerping failed: parameter x is not a channel {r, g, b, a}."));
    CHECK_EQ(Error([&] { dropdown->header.border.SetThickness(-1.0f); }),
             std::string("In DropDown dd in Border header.border: Negative thickness."));
    CHECK_EQ(Error([&] { dropdown->list.SetDividerThickness(-1.0f); }),
             std::string("In DropDown dd in MenuList list: Cannot set list divider thickness: cannot be negative."));
    CHECK_EQ(Error([&] { indicator->dots.SetCount(0); }),
             std::string("In ProgressIndicator pi in Dots dots: Dot count less than 1 - cannot set it."));
    // an unset override
    CHECK_EQ(Error([&] { dropdown->header.font.GetFontSize(); }),
             std::string("In DropDown dd in OverrideFont header.font: GetFontSize: font not set"));
    CHECK_EQ(Error([&] { dropdown->header.colour.GetColour(); }),
             std::string("In DropDown dd in OverrideColour header.colour: GetColour: colour not set"));
    // a part, and a property of a part
    CHECK_EQ(Error([&] { spinner->incrementButton.SetPressedTime(-1.0f); }),
             std::string("In EditableSpinner es in EmbeddedButton incrementButton: pressed time must be a non-negative finite number."));
    CHECK_EQ(Error([&] { spinner->incrementButton.font.SetFontSize(-1.0f); }),
             std::string("In EditableSpinner es in EmbeddedButton incrementButton in Font font: Negative font size."));
    CHECK_EQ(Error([&] { combo->addArea.promptFont.SetFontSize(1.0f); }),
             std::string("In ComboBox cb in EmbeddedTextField addArea in OverrideFont promptFont: SetFontSize: font not set"));
    // on its own
    CHECK_EQ(Error([] { fx::Font().SetFontSize(-1.0f); }), std::string("In Font: Negative font size."));
}

TEST(errors_follow_renamed_radio_buttons) {
    GUI gui;
    auto* group = gui.AddRadioGroup("rg");
    group->AddButton("old");
    group->ChangeButtonLabel("old", "new");
    std::vector<fx::Item*> parts;
    group->GetParts(parts);
    auto* button = dynamic_cast<fx::CheckBox*>(parts.at(0));
    CHECK_EQ(Error([&] { button->border.SetThickness(-1.0f); }),
             std::string("In RadioGroup rg in EmbeddedCheckBox new in Border border: Negative thickness."));
}

TEST(errors_from_static_methods_get_the_widget_too) {
    GUI gui;
    auto* label = gui.AddLabel("lbl");
    auto* spinner = gui.AddSpinner("sp");
    auto* dropdown = gui.AddDropDown<std::string>("dd");

    CHECK_EQ(Error([&] { label->colour.SetColour("nope"); }),
             std::string("In Label lbl in Colour colour: In Colour StringToColour: No colour found."));
    CHECK_EQ(Error([&] { dropdown->header.colour.SetColour("nope"); }),
             std::string("In DropDown dd in OverrideColour header.colour: In Colour StringToColour: No colour found."));
    CHECK_EQ(Error([&] { label->alignment.SetAlignment("sideways"); }),
             std::string("In Label lbl in Alignment alignment: In Alignment StringToAlignment: No alignment of such name found: sideways"));
    CHECK_EQ(Error([&] { spinner->numberFormat.SetPrecision(10); }),
             std::string("In Spinner sp in NumberFormat numberFormat: In NumberFormat CheckPrecision: Precision must be between 0 and 9."));
    CHECK_EQ(Error([&] { spinner->RoundTo(0.0f, 0.0f); }),
             std::string("In Spinner sp: In NumericValue Round: step equal to 0."));
    CHECK_EQ(Error([&] { spinner->StepTo(0.0f, 0.0f); }),
             std::string("In Spinner sp: In NumericValue Step: step equal to 0."));

    // and the type survives being thrown again
    CHECK_THROWS_AS(label->colour.SetColour("nope"), std::out_of_range);
    CHECK_THROWS_AS(label->colour.SetColour(""), std::invalid_argument);
    CHECK_THROWS_AS(dropdown->header.colour.SetColour("nope"), std::out_of_range);
    CHECK_THROWS_AS(label->alignment.SetAlignment("sideways"), std::invalid_argument);
    CHECK_THROWS_AS(spinner->numberFormat.SetPrecision(10), std::out_of_range);
    CHECK_THROWS_AS(spinner->RoundTo(0.0f, 0.0f), std::invalid_argument);
}

TEST(errors_name_the_widget_once) {
    GUI gui;
    auto* spinner = gui.AddSpinner("sp");
    spinner->SetValue(std::numeric_limits<float>::max());
    // rounding up overflows, so it's setting the value that fails
    CHECK_EQ(Error([&] { spinner->RoundTo(std::numeric_limits<float>::max() / 1.5f, 0.0f); }),
             std::string("In Spinner sp: value must be a finite number."));
}

TEST(errors_from_rounding_without_bounds) {
    GUI gui;
    auto* widget = gui.AddItem<PlainValue>("pv");
    widget->SetValue(7.0f);
    widget->StepTo(5.0f, 0.0f);
    CHECK_EQ(widget->GetValue(), 10.0f);
    CHECK_EQ(Error([&] { widget->StepTo(0.0f, 0.0f); }),
             std::string("In PlainValue pv: In NumericValue Step: step equal to 0."));
    CHECK_EQ(Error([&] { widget->RoundTo(0.0f, 0.0f); }),
             std::string("In PlainValue pv: In NumericValue Round: step equal to 0."));
}

TEST(errors_from_an_impossible_alignment) {
    GUI gui;
    auto* label = gui.AddLabel("lbl");
    label->alignment.SetAlignment(static_cast<fx::Alignment::Alignments>(99));
    CHECK_EQ(Error([&] { label->alignment.GetAlignmentString(); }),
             std::string("In Label lbl in Alignment alignment: In Alignment AlignmentToString: No alignment found"));
}

TEST(embedded_radio_button_acts_only_when_focused) {
    GUI gui;
    auto* group = gui.AddRadioGroup("group");
    group->AddButton("a");
    group->AddButton("b");
    std::vector<fx::Item*> parts;
    group->GetParts(parts);
    auto* b = dynamic_cast<fx::CheckBox*>(parts.at(1));
    const bool pressed = b->IsPressed();
    b->Defocus();
    b->DoFocusAction(0.1f);
    CHECK_EQ(b->IsPressed(), pressed);
}
