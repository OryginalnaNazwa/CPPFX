#include "harness.hpp"
#include "mock_widgets.hpp"

#include <functional>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

/**********************************************************************
 *  Tests for GUI's global setters on every widget there is.
 *
 *  Most of them record all properties, call a setter and check that
 *  exactly the right ones changed - so also that nothing else did.
 *  Simple cases are in test_gui.cpp, loaded fonts in tests/gl.
 **********************************************************************/

using namespace mocks;
using fx::GUI;

namespace {

/// A widget with a font nobody told the GUI about, and one that registers its own.
class CustomWidget : public fx::Item {
public:
    CustomWidget() : Item("CustomWidget") {}
    fx::Font title{this, "title"};
    fx::OverrideFont subtitle{this, "subtitle"};
    fx::NumberFormat format{this, "format"};
    fx::Font secret{this, "secret"}; ///< not registered

    void GetProperties(std::vector<fx::Property*>& out) override {
        Item::GetProperties(out);
        out.insert(out.end(), {&title, &subtitle, &format});
    }
    void DrawMyself() const override {}
    void DoFocusAction(float) override {}
    static std::string GetClassID() { return "CustomWidget"; }
};

/// Reaches the protected list of callbacks.
struct Callbacks : fx::Item {
    static std::vector<fx::Callback*> Of(fx::Item* item) {
        std::vector<fx::Callback*> out;
        (item->*&Callbacks::GetCallbacks)(out);
        return out;
    }
};

struct EveryWidget {
    GUI gui;
    std::vector<fx::Item*> items; ///< what the GUI holds, without parts

    EveryWidget() {
        auto* group = gui.AddRadioGroup("RadioGroup");
        group->AddButton("first");
        group->AddButton("second");
        auto* box = gui.AddVBox("VBox");
        auto* child = gui.AddLabel("child");
        box->AddItem(child);
        items = {
            group, box, child, gui.AddAnchorPane("AnchorPane"), gui.AddButton("Button"), gui.AddCheckBox("CheckBox"),
            gui.AddCircle("Circle"), gui.AddComboBox("ComboBox"), gui.AddDropDown<std::string>("DropDown"),
            gui.AddEditableSpinner("EditableSpinner"), gui.AddHBox("HBox"), gui.AddLabel("Label"),
            gui.AddLine("Line"), gui.AddList<std::string>("List"), gui.AddNumericField("NumericField"),
            gui.AddPasswordField("PasswordField"), gui.AddPieChart("PieChart"), gui.AddPressedButton("PressedButton"),
            gui.AddProgressBar("ProgressBar"), gui.AddProgressIndicator("ProgressIndicator"),
            gui.AddRadioButton("RadioButton"), gui.AddRectangle("Rectangle"),
            gui.AddSearchableDropDown("SearchableDropDown"), gui.AddSlider("Slider"), gui.AddSpinner("Spinner"),
            gui.AddSprite("Sprite"), gui.AddSquare("Square"), gui.AddTextField("TextField"), gui.AddWorkspace("Workspace"),
            gui.AddItem<CustomWidget>("CustomWidget"),
        };
        CHECK_EQ(gui.GetItemsIDs().size(), items.size());
    }

    std::vector<fx::Property*> Properties() const { ///< all of them, however deep
        std::vector<fx::Item*> all = items;
        for (size_t i = 0; i < all.size(); ++i) all[i]->GetParts(all);
        std::vector<fx::Property*> out;
        for (auto* item : all) item->GetProperties(out);
        for (size_t i = 0; i < out.size(); ++i) out[i]->GetProperties(out);
        return out;
    }
};

/// Sets `same` to whether the property equals its saved copy, if P is its type.
template <typename P>
bool Compare(const fx::Property* property, const fx::Property* saved, bool& same) {
    const auto* now = dynamic_cast<const P*>(property);
    if (!now) return false;
    same = *now == *dynamic_cast<const P*>(saved);
    return true;
}

template <typename P>
bool Copy(const fx::Property* property, std::unique_ptr<fx::Property>& copy) {
    const auto* typed = dynamic_cast<const P*>(property);
    if (typed) copy = std::make_unique<P>(*typed);
    return typed;
}

/// Runs the action and returns every property it changed.
/// Header, Sweep etc. are skipped, what's inside them is not.
std::set<fx::Property*> Changed(const EveryWidget& all, const std::function<void()>& action) {
    std::vector<std::pair<fx::Property*, std::unique_ptr<fx::Property>>> saved;
    for (auto* property : all.Properties()) {
        std::unique_ptr<fx::Property> copy;
        const bool known = Copy<fx::Font>(property, copy) || Copy<fx::OverrideFont>(property, copy)
                        || Copy<fx::Colour>(property, copy) || Copy<fx::OverrideColour>(property, copy)
                        || Copy<fx::Border>(property, copy) || Copy<fx::Alignment>(property, copy)
                        || Copy<fx::NumberFormat>(property, copy);
        if (known) saved.emplace_back(property, std::move(copy));
    }
    CHECK(saved.size() > 200); // really everything

    action();

    std::set<fx::Property*> changed;
    for (const auto& [property, copy] : saved) {
        bool same = true;
        (void)(Compare<fx::Font>(property, copy.get(), same) || Compare<fx::OverrideFont>(property, copy.get(), same)
            || Compare<fx::Colour>(property, copy.get(), same) || Compare<fx::OverrideColour>(property, copy.get(), same)
            || Compare<fx::Border>(property, copy.get(), same) || Compare<fx::Alignment>(property, copy.get(), same)
            || Compare<fx::NumberFormat>(property, copy.get(), same));
        if (!same) changed.insert(property);
    }
    return changed;
}

/// Properties that satisfy the condition.
std::set<fx::Property*> Which(const EveryWidget& all, const std::function<bool(fx::Property*)>& condition) {
    std::set<fx::Property*> out;
    for (auto* property : all.Properties()) {
        if (condition(property)) out.insert(property);
    }
    return out;
}

/// Same sets? Prints the first differing property, a plain CHECK would say nothing useful.
void CheckSame(const std::set<fx::Property*>& got, const std::set<fx::Property*>& expected) {
    const auto name = [](const fx::Property* property) {
        return property->GetOwner()->GetFxID() + " " + property->GetOwner()->GetID() + " " + property->GetID();
    };
    std::string missing, extra;
    for (const auto* property : expected) if (!got.contains(const_cast<fx::Property*>(property))) missing = name(property);
    for (const auto* property : got) if (!expected.contains(const_cast<fx::Property*>(property))) extra = name(property);
    CHECK_EQ("not changed: " + missing, std::string("not changed: "));
    CHECK_EQ("changed by mistake: " + extra, std::string("changed by mistake: "));
}

bool IsOwn(const EveryWidget& all, const fx::Property* property) {
    for (const auto* item : all.items) if (property->GetOwner() == item) return true;
    return false; // belongs to a part
}

fx::Font Fancy() {
    fx::Font font(41.0f);
    font.SetSpacing(3.0f);
    font.SetLineSpacing(5.0f);
    font.SetLoadSize(50);
    font.SetCharset(fx::Font::Charset::GREEK);
    font.colour.SetColour(MAROON);
    return font;
}

}

// --- fonts --------------------------------------------------------------------------

TEST(global_font_changes_every_font_and_nothing_else) {
    EveryWidget all;
    const fx::Font font = Fancy();
    const auto changed = Changed(all, [&] { all.gui.SetGlobalFont(font); });
    const auto fonts = Which(all, [](fx::Property* p) { return dynamic_cast<fx::Font*>(p) != nullptr; });
    auto expected = fonts;
    for (auto* property : fonts) expected.insert(&dynamic_cast<fx::Font*>(property)->colour);
    CHECK(fonts.size() > 25);
    CheckSame(changed, expected);
    for (auto* property : fonts) {
        CHECK(*dynamic_cast<fx::Font*>(property) == font);
    }
}

TEST(global_font_reaches_custom_widgets_only_as_far_as_they_register) {
    EveryWidget all;
    auto* custom = all.gui.GetItem<CustomWidget>("CustomWidget");
    custom->subtitle.SetFont(fx::Font(10.0f));
    const fx::Font font = Fancy();
    all.gui.SetGlobalFont(font);
    CHECK(custom->title == font);
    CHECK(custom->subtitle.GetOverride() == font);
    CHECK(!(custom->secret == font));
}

TEST(global_font_replaces_set_overrides_everywhere) {
    EveryWidget all;
    const auto overrides = Which(all, [](fx::Property* p) { return dynamic_cast<fx::OverrideFont*>(p) != nullptr; });
    CHECK(overrides.size() >= 12); // dropdowns' headers and lists, prompts, the custom one

    all.gui.SetGlobalFont(Fancy());
    for (auto* property : overrides) CHECK(!dynamic_cast<fx::OverrideFont*>(property)->IsOverridden());

    for (auto* property : overrides) dynamic_cast<fx::OverrideFont*>(property)->SetFont(fx::Font(9.0f));
    all.gui.SetGlobalFont(Fancy());
    for (auto* property : overrides) {
        auto* font = dynamic_cast<fx::OverrideFont*>(property);
        CHECK(font->IsOverridden());
        CHECK(font->GetOverride() == Fancy());
        CHECK(font->GetOwner() != nullptr);
    }
}

TEST(global_font_can_come_from_a_widget_in_the_gui) {
    GUI gui;
    auto* a = gui.AddLabel("a");
    auto* b = gui.AddLabel("b");
    a->font = Fancy();
    gui.SetGlobalFont(a->font);
    CHECK(a->font == Fancy());
    CHECK(b->font == Fancy());
}

TEST(global_font_leaves_prompts_grey) {
    EveryWidget all;
    all.gui.SetGlobalFont(Fancy());
    int prompts = 0;
    for (auto* property : all.Properties()) {
        if (property->GetID() != "promptColour") continue;
        ++prompts;
        CHECK(*dynamic_cast<fx::Colour*>(property) == fx::Colour(GRAY));
    }
    CHECK_EQ(prompts, 6); // 3 fields, 3 in composites
}

// --- borders and colours ------------------------------------------------------------

TEST(global_border_changes_every_items_own_border_and_nothing_else) {
    EveryWidget all;
    const auto borders = Which(all, [&](fx::Property* p) { return p->GetID() == "border" && IsOwn(all, p); });
    CHECK_EQ(borders.size(), all.items.size());
    auto withColours = borders;
    for (auto* border : borders) withColours.insert(&dynamic_cast<fx::Border*>(border)->colour);

    CheckSame(Changed(all, [&] { all.gui.SetGlobalBorder(7.0f); }), borders);
    CheckSame(Changed(all, [&] { all.gui.SetGlobalBorder(8.0f, RED); }), withColours);
    CheckSame(Changed(all, [&] { all.gui.SetGlobalBorder(8.0f, RED); }), {}); // already like that
    CheckSame(Changed(all, [&] {
        all.gui.SetGlobalBorder(8.0f, RED, [](const fx::Border&, float, float, float, float) {});
    }), borders);
    CheckSame(Changed(all, [&] { all.gui.SetGlobalBorder(fx::Border()); }), withColours);
}

TEST(global_border_calls_the_given_drawing_method) {
    GUI gui;
    auto* label = gui.AddLabel("label");
    auto* button = gui.AddButton("button");
    int drawn = 0;
    float thickness = 0.0f;
    gui.SetGlobalBorder(6.0f, RED, [&](const fx::Border& border, float, float, float, float) {
        ++drawn;
        thickness = border.GetThickness();
    });
    label->border.DrawMyself(0, 0, 10, 10);
    button->border.DrawMyself(0, 0, 10, 10);
    CHECK_EQ(drawn, 2);
    CHECK_EQ(thickness, 6.0f);
}

TEST(global_primary_colour_changes_only_primary_colours) {
    EveryWidget all;
    const auto primary = Which(all, [&](fx::Property* p) { return p->GetID() == "colour" && IsOwn(all, p); });
    CHECK_EQ(primary.size(), all.items.size());
    CheckSame(Changed(all, [&] { all.gui.SetGlobalPrimaryColour(VIOLET); }), primary);
    CheckSame(Changed(all, [&] { all.gui.SetGlobalPrimaryColour("LIME"); }), primary);
    CheckSame(Changed(all, [&] { all.gui.SetGlobalPrimaryColour(fx::Colour(GOLD)); }), primary);
}

TEST(global_setters_change_nothing_when_they_throw) {
    EveryWidget all;
    CheckSame(Changed(all, [&] {
        CHECK_THROWS_AS(all.gui.SetGlobalBorder(-1.0f), std::invalid_argument);
        CHECK_THROWS_AS(all.gui.SetGlobalBorder(-1.0f, RED), std::invalid_argument);
        CHECK_THROWS_AS(all.gui.SetGlobalBorder(-1.0f, RED, nullptr), std::invalid_argument);
        CHECK_THROWS_AS(all.gui.SetGlobalPrimaryColour("not a colour"), std::out_of_range);
        CHECK_THROWS_AS(all.gui.SetGlobalPrimaryColour("#12"), std::invalid_argument);
        CHECK_THROWS_AS(all.gui.SetGlobalFont(::Font{}), std::invalid_argument);
    }), {});
}

// --- number formats -----------------------------------------------------------------

TEST(global_number_format_changes_every_items_own_format_and_nothing_else) {
    EveryWidget all;
    const auto formats = Which(all, [&](fx::Property* p) { return dynamic_cast<fx::NumberFormat*>(p) && IsOwn(all, p); });
    CHECK_EQ(formats.size(), size_t(5)); // Slider, Spinner, EditableSpinner, NumericField, the custom one
    const fx::NumberFormat format(5, fx::NumberFormat::KEEP);
    CheckSame(Changed(all, [&] { all.gui.SetGlobalNumberFormat(format); }), formats);
    for (auto* property : formats) CHECK(*dynamic_cast<fx::NumberFormat*>(property) == format);
}

TEST(global_number_format_shows_up_in_widgets) {
    GUI gui;
    auto* field = gui.AddNumericField("field");
    auto* spinner = gui.AddEditableSpinner("spinner");
    field->SetValue(1.25f);
    spinner->SetValue(1.25f);

    gui.SetGlobalNumberFormat(fx::NumberFormat(4, fx::NumberFormat::KEEP));
    spinner->DoPassiveAction(0.0f);
    CHECK_EQ(spinner->editArea.GetText(), std::string("1.2500"));
    CHECK_EQ(field->GetText(), std::string("1.25")); // until the next SetValue
    field->SetValue(field->GetValue());
    CHECK_EQ(field->GetText(), std::string("1.2500"));
    CHECK_EQ(field->GetValue(), 1.25f);
    CHECK_EQ(spinner->GetValue(), 1.25f);
}

// --- callbacks ----------------------------------------------------------------------

TEST(global_callback_sets_every_items_own_callback_and_nothing_else) {
    for (const std::string id : {"onClick", "onMove", "onChange", "onFocus", "onResize", "onHover", "onDehover"}) {
        EveryWidget all;
        std::set<fx::Callback*> before;
        for (auto* item : all.items) {
            for (auto* callback : Callbacks::Of(item)) if (callback->IsSet()) before.insert(callback);
        }
        std::vector<fx::Item*> called;
        all.gui.SetGlobalCallback(id, [&called](fx::Item* item) { called.push_back(item); });

        for (auto* item : all.items) {
            for (auto* callback : Callbacks::Of(item)) {
                const bool target = callback->GetOwner() == item && callback->GetID() == id;
                CHECK_EQ(callback->IsSet(), target || before.contains(callback));
                if (!target) continue;
                callback->Arm();
                callback->Do();
                CHECK(called.back() == item);
            }
        }
        CHECK(called == all.items); // each one once, in this order
    }
}

TEST(global_callback_reaches_callbacks_only_some_widgets_have) {
    EveryWidget all;
    auto* mock = all.gui.AddItem<MockWidget>("mock");
    std::vector<fx::Item*> called;
    const auto note = [&called](fx::Item* item) { called.push_back(item); };
    all.gui.SetGlobalCallback("onSubmit", note);
    all.gui.SetGlobalCallback("onCommit", note);
    all.gui.SetGlobalCallback("onPoke", note);

    auto* spinner = all.gui.GetItem<fx::EditableSpinner>("EditableSpinner");
    CHECK(!spinner->editArea.onSubmit.IsSet()); // belongs to a part
    for (const std::string id : {"TextField", "NumericField", "PasswordField"}) {
        CHECK(all.gui.GetItem<fx::TextField>(id)->onSubmit.IsSet());
    }
    CHECK(all.gui.GetItem<fx::ComboBox>("ComboBox")->onCommit.IsSet());
    mock->onPoke.Arm();
    mock->onPoke.Do();
    CHECK(called == std::vector<fx::Item*>{mock});
}

TEST(global_callback_fires_through_the_gui) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    auto* b = gui.AddItem<MockWidget>("b");
    std::vector<std::string> called;
    gui.SetGlobalCallback("onPoke", [&called](fx::Item* item) { called.push_back(item->GetID()); });
    Camera2D camera{};
    camera.zoom = 1.0f;
    gui.DoUI(camera); // the first frame disarms new items
    b->Poke();
    gui.DoUI(camera);
    CHECK(called == std::vector<std::string>{"b"});
    a->Poke();
    gui.DoUI(camera);
    gui.DoUI(camera);
    CHECK(called == (std::vector<std::string>{"b", "a"}));
}

TEST(global_callback_can_replace_itself_and_remove_its_item) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    gui.AddItem<MockWidget>("b");
    Camera2D camera{};
    camera.zoom = 1.0f;
    gui.DoUI(camera);

    int first = 0, second = 0;
    gui.SetGlobalCallback("onPoke", [&](fx::Item* item) {
        ++first;
        gui.SetGlobalCallback("onPoke", [&second]() { ++second; });
        gui.RemoveItem(item);
        CHECK(item->GetID() == "a"); // still alive until the end of the frame
    });
    a->Poke();
    gui.DoUI(camera);
    CHECK_EQ(first, 1);
    CHECK(!gui.HasItem("a"));
    gui.GetItem<MockWidget>("b")->Poke();
    gui.DoUI(camera);
    CHECK_EQ(first, 1);
    CHECK_EQ(second, 1);
}

// --- fitting ------------------------------------------------------------------------

TEST(global_fit_to_text_does_the_same_as_fitting_each) {
    EveryWidget global, separate;
    for (auto* all : {&global, &separate}) {
        for (auto* item : all->items) item->SetDimensions(640.0f, 480.0f);
    }
    global.gui.GlobalFitToText();
    int fitted = 0;
    for (auto* item : separate.items) {
        auto* text = dynamic_cast<fx::TextItem*>(item);
        if (!text || !text->IsExpandingToTextAutomatically()) continue;
        text->FitToText();
        ++fitted;
    }
    CHECK(fitted > 3);
    for (size_t i = 0; i < global.items.size(); ++i) {
        CHECK_EQ(global.items[i]->GetWidth(), separate.items[i]->GetWidth());
        CHECK_EQ(global.items[i]->GetHeight(), separate.items[i]->GetHeight());
    }
    CheckSame(Changed(global, [&] { global.gui.GlobalFitToText(); }), {});
}

// --- which items ----------------------------------------------------------------------

TEST(global_setters_do_nothing_in_an_empty_gui) {
    GUI gui;
    gui.SetGlobalFont(Fancy());
    gui.SetGlobalFont(::Font{});
    gui.SetGlobalBorder(5.0f);
    gui.SetGlobalBorder(fx::Border());
    gui.SetGlobalNumberFormat(fx::NumberFormat(3));
    gui.SetGlobalCallback("onClick", []() {});
    gui.GlobalFitToText();
    CHECK(gui.GetItemsIDs().empty());
}

TEST(global_setters_leave_later_items_alone) {
    GUI gui, untouched;
    gui.AddSpinner("before");
    gui.SetGlobalFont(Fancy());
    gui.SetGlobalBorder(5.0f, RED);
    gui.SetGlobalNumberFormat(fx::NumberFormat(7));
    gui.SetGlobalCallback("onClick", []() {});

    auto* after = gui.AddSpinner("after");
    auto* fresh = untouched.AddSpinner("fresh");
    CHECK(after->font == fresh->font);
    CHECK(after->border == fresh->border);
    CHECK(after->numberFormat == fresh->numberFormat);
    CHECK(!after->onClick.IsSet());
}

TEST(global_setters_skip_removed_items) {
    GUI gui;
    gui.AddLabel("removed");
    auto* kept = gui.AddLabel("kept");
    gui.RemoveItem("removed");
    std::vector<fx::Item*> called;
    gui.SetGlobalCallback("onClick", [&called](fx::Item* item) { called.push_back(item); });
    gui.SetGlobalFont(Fancy());
    kept->onClick.Arm();
    kept->onClick.Do();
    CHECK(called == std::vector<fx::Item*>{kept});
    CHECK(kept->font == Fancy());
}
