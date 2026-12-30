#include "harness.hpp"
#include "mock_widgets.hpp"

#include <iterator>
#include <random>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>

/**********************************************************************
 *  Tests for CPPFX::GUI: IDs, ownership, priorities, callbacks and
 *  custom widgets.
 *
 *  Headless. DoUI runs without a window as long as nothing visible draws
 *  and nothing is screen based, which is why these use mock widgets.
 *  Without a window the cursor is never on screen, so clicks and hover
 *  are tested in gl/test_gui_gl.cpp.
 *
 *  Callbacks armed before an item's first frame get disarmed, so tests
 *  run one frame before arming anything.
 **********************************************************************/

using namespace mocks;
using fx::GUI;

namespace {

Camera2D Cam() {
    Camera2D camera{};
    camera.zoom = 1.0f;
    return camera;
}

void Frames(GUI& gui, int count = 1) {
    for (int i = 0; i < count; ++i) gui.DoUI(Cam());
}

/// Runs a frame and returns IDs in the order they were drawn, "a b c".
std::string DrawOrder(GUI& gui) {
    drawLog.clear();
    Frames(gui);
    std::string out;
    for (const auto& id : drawLog) out += (out.empty() ? "" : " ") + id;
    return out;
}

/// Message of the exception, or "" if there was none.
template <typename F>
std::string MessageOf(F f) {
    try { f(); } catch (const std::exception& e) { return e.what(); }
    return "";
}

bool Contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

template <typename T>
concept Addable = requires(GUI& gui) { gui.AddItem<T>(); };
template <typename T>
concept Gettable = requires(const GUI& gui) { gui.GetItem<T>("x"); };
template <typename T>
concept Renamable = requires(T& item) { item.SetID("x"); };

}

// --- what AddItem and GetItem accept ------------------------------------

static_assert(Addable<MockWidget>);
static_assert(Addable<MinimalWidget>);
static_assert(Addable<MockContainer>);
static_assert(Addable<FancyButton>);
static_assert(Addable<TemplatedWidget<std::string>>);
static_assert(!Addable<int>);
static_assert(!Addable<std::string>);
static_assert(!Addable<fx::Item>);       // abstract
static_assert(!Addable<fx::Container>);  // abstract
static_assert(!Addable<fx::EmbeddedButton>);       // parts of other widgets
static_assert(!Addable<fx::EmbeddedTextField>);
static_assert(!Addable<fx::EmbeddedNumericField>);
static_assert(Gettable<fx::Item>);       // fine, it's only a lookup
static_assert(Gettable<fx::Container>);
static_assert(!Gettable<int>);

// IDs are the GUI's business: a changed one would no longer match its records
static_assert(!Renamable<fx::Item>);
static_assert(!Renamable<fx::Label>);
static_assert(!Renamable<MockWidget>);

// --- version --------------------------------------------------------------

TEST(gui_version_string_matches_macros) {
    const std::string expected = "@(#)CPPFX " + std::to_string(CPPFX_VERSION_MAJOR) + "."
                               + std::to_string(CPPFX_VERSION_MINOR) + "." + std::to_string(CPPFX_VERSION_PATCH);
    CHECK_EQ(std::string(fx::CPPFX_VERSION_STRING), expected);
    CHECK_EQ(CPPFX_VERSION, (CPPFX_VERSION_MAJOR * 10000) + (CPPFX_VERSION_MINOR * 100) + CPPFX_VERSION_PATCH);
}

// --- IDs ------------------------------------------------------------------

TEST(gui_automatic_ids_count_per_type) {
    GUI gui;
    CHECK_EQ(gui.AddItem<MockWidget>()->GetID(), "GUI_AUTO_MockWidget_0");
    CHECK_EQ(gui.AddItem<MockWidget>()->GetID(), "GUI_AUTO_MockWidget_1");
    CHECK_EQ(gui.AddItem<MinimalWidget>()->GetID(), "GUI_AUTO_MinimalWidget_0");
    CHECK_EQ(gui.AddLabel()->GetID(), "GUI_AUTO_Label_0");
}

TEST(gui_named_items_count_towards_automatic_ids) {
    GUI gui;
    gui.AddItem<MockWidget>("named");
    CHECK_EQ(gui.AddItem<MockWidget>()->GetID(), "GUI_AUTO_MockWidget_1");
}

TEST(gui_automatic_id_is_not_reused_after_removal) {
    GUI gui;
    gui.AddItem<MockWidget>();
    gui.AddItem<MockWidget>();
    gui.RemoveItem("GUI_AUTO_MockWidget_0");
    CHECK_EQ(gui.AddItem<MockWidget>()->GetID(), "GUI_AUTO_MockWidget_2");
    gui.RemoveItem("GUI_AUTO_MockWidget_2");
    CHECK_EQ(gui.AddItem<MockWidget>()->GetID(), "GUI_AUTO_MockWidget_3");
}

TEST(gui_rejects_taken_id) {
    GUI gui;
    auto* first = gui.AddItem<MockWidget>("a");
    CHECK_THROWS_AS(gui.AddItem<MockWidget>("a"), std::invalid_argument);
    CHECK_THROWS_AS(gui.AddLabel("a"), std::invalid_argument); // another type makes no difference
    CHECK(gui.GetItem<MockWidget>("a") == first);
}

TEST(gui_rejects_ids_with_automatic_prefix) {
    GUI gui;
    CHECK_THROWS_AS(gui.AddItem<MockWidget>("GUI_AUTO_"), std::invalid_argument);
    CHECK_THROWS_AS(gui.AddItem<MockWidget>("GUI_AUTO_MockWidget_0"), std::invalid_argument);
    CHECK_THROWS_AS(gui.AddLabel("GUI_AUTO_whatever"), std::invalid_argument);
    CHECK(gui.GetItemsIDs().empty());
    gui.AddItem<MockWidget>("my_GUI_AUTO_"); // only the beginning matters
    CHECK(gui.HasItem("my_GUI_AUTO_"));
}

TEST(gui_recognises_automatic_ids) {
    CHECK_EQ(GUI::GetAutomaticIDPrefix(), "GUI_AUTO_");
    CHECK(GUI::IsIDAutomatic("GUI_AUTO_Label_0"));
    CHECK(GUI::IsIDAutomatic("GUI_AUTO_"));
    CHECK(!GUI::IsIDAutomatic("GUI_AUTO"));
    CHECK(!GUI::IsIDAutomatic("gui_auto_Label_0"));
    CHECK(!GUI::IsIDAutomatic(" GUI_AUTO_Label_0"));
    CHECK(!GUI::IsIDAutomatic(""));
}

TEST(gui_failed_add_leaves_no_trace) {
    const int before = MockWidget::alive;
    GUI gui;
    gui.AddItem<MockWidget>("a");
    CHECK_THROWS_AS(gui.AddItem<MockWidget>("a"), std::invalid_argument);
    CHECK_THROWS_AS(gui.AddItem<MockWidget>("GUI_AUTO_x"), std::invalid_argument);
    CHECK_EQ(gui.GetItemsIDs().size(), 1u);
    CHECK_EQ(gui.GetTotalItemCount("MockWidget"), 1u);
    CHECK_EQ(MockWidget::alive - before, 1);
    CHECK_EQ(DrawOrder(gui), "a");
}

TEST(gui_id_is_free_again_after_removal) {
    GUI gui;
    gui.AddItem<MockWidget>("a");
    gui.RemoveItem("a");
    CHECK(!gui.IsIDTaken("a"));
    gui.AddItem<MinimalWidget>("a");
    CHECK(gui.GetItem<MinimalWidget>("a") != nullptr);
}

TEST(gui_odd_ids_work) {
    GUI gui;
    const std::string longID(10000, 'x');
    for (const std::string& id : {std::string(" "), std::string("zażółć gęślą jaźń"), std::string("a\nb"),
                                  std::string("a\0b", 3), longID}) {
        auto* item = gui.AddItem<MockWidget>(id);
        CHECK(gui.GetItem<MockWidget>(id) == item);
    }
    CHECK(!gui.HasItem("a")); // not cut at the \0
    CHECK_EQ(gui.GetItemsIDs().size(), 5u);
}

TEST(gui_lists_ids) {
    GUI gui;
    CHECK(gui.GetItemsIDs().empty());
    gui.AddItem<MockWidget>("a");
    gui.AddItem<MockWidget>();
    gui.AddItem<MockWidget>("b");
    gui.RemoveItem("b");
    CHECK(gui.GetItemsIDs() == (std::unordered_set<std::string>{"a", "GUI_AUTO_MockWidget_1"}));
}

TEST(gui_total_count_includes_removed_items) {
    GUI gui;
    CHECK_EQ(gui.GetTotalItemCount("MockWidget"), 0u);
    gui.AddItem<MockWidget>("a");
    gui.AddItem<MockWidget>();
    gui.RemoveItem("a");
    CHECK_EQ(gui.GetTotalItemCount("MockWidget"), 2u);
    CHECK_EQ(gui.GetTotalItemCount("no such widget"), 0u);
}

// --- built-in widgets -------------------------------------------------------

// Every Add/Get pair, so a wrong type or a typo in one of them can't hide.
#define CHECK_ADD_GET(Type, fxid)                                              \
    do {                                                                       \
        GUI gui;                                                               \
        gui.AddItem<MockWidget>("mock");                                       \
        auto* item = gui.Add##Type("id");                                      \
        CHECK(item != nullptr);                                                \
        CHECK(gui.Get##Type("id") == item);                                    \
        CHECK_EQ(item->GetID(), "id");                                         \
        CHECK_EQ(item->GetFxID(), fxid);                                       \
        CHECK_EQ(item->GetClassID(), fxid);                                    \
        CHECK_EQ(gui.GetTotalItemCount(fxid), 1u);                             \
        CHECK(gui.Add##Type() != item);                                        \
        CHECK(gui.HasItem(std::string("GUI_AUTO_") + (fxid) + "_1"));          \
        CHECK_THROWS_AS(gui.Add##Type("id"), std::invalid_argument);           \
        CHECK_THROWS_AS(gui.Get##Type("mock"), std::runtime_error);            \
        CHECK_THROWS_AS(gui.Get##Type("nope"), std::out_of_range);             \
        gui.RemoveItem(item);                                                  \
        CHECK_THROWS_AS(gui.Get##Type("id"), std::out_of_range);               \
    } while (0)

TEST(gui_adds_and_gets_every_builtin) {
    CHECK_ADD_GET(TextField, "TextField");
    CHECK_ADD_GET(NumericField, "NumericField");
    CHECK_ADD_GET(Label, "Label");
    CHECK_ADD_GET(Button, "Button");
    CHECK_ADD_GET(CheckBox, "CheckBox");
    CHECK_ADD_GET(AnchorPane, "AnchorPane");
    CHECK_ADD_GET(VBox, "VBox");
    CHECK_ADD_GET(HBox, "HBox");
    CHECK_ADD_GET(Spinner, "Spinner");
    CHECK_ADD_GET(EditableSpinner, "EditableSpinner");
    CHECK_ADD_GET(Workspace, "Workspace");
    CHECK_ADD_GET(PasswordField, "PasswordField");
    CHECK_ADD_GET(ProgressIndicator, "ProgressIndicator");
    CHECK_ADD_GET(ProgressBar, "ProgressBar");
    CHECK_ADD_GET(PressedButton, "PressedButton");
    CHECK_ADD_GET(PieChart, "PieChart");
    CHECK_ADD_GET(DropDown<int>, "DropDown");
    CHECK_ADD_GET(DropDown<std::string>, "DropDown");
    CHECK_ADD_GET(ComboBox, "ComboBox");
    CHECK_ADD_GET(SearchableDropDown, "SearchableDropDown");
    CHECK_ADD_GET(List<int>, "List");
    CHECK_ADD_GET(Line, "Line");
    CHECK_ADD_GET(Square, "Square");
    CHECK_ADD_GET(Rectangle, "Rectangle");
    CHECK_ADD_GET(Circle, "Circle");
    CHECK_ADD_GET(RadioButton, "CheckBox"); // a CheckBox with other defaults
    CHECK_ADD_GET(RadioGroup, "RadioGroup");
    CHECK_ADD_GET(Sprite, "Sprite");
    CHECK_ADD_GET(Slider, "Slider");
}

TEST(gui_gets_widgets_through_their_bases) {
    GUI gui;
    auto* field = gui.AddPasswordField("field");
    auto* radio = gui.AddRadioButton("radio");
    auto* box = gui.AddVBox("box");
    CHECK(gui.GetTextField("field") == field);
    CHECK(gui.GetItem<fx::TextItem>("field") == field);
    CHECK(gui.GetItem<fx::Item>("field") == field);
    CHECK(gui.GetCheckBox("radio") == radio);
    CHECK(gui.GetItem<fx::Container>("box") == box);
    gui.AddTextField("plain");
    CHECK_THROWS_AS(gui.GetPasswordField("plain"), std::runtime_error); // not the other way round
}

TEST(gui_template_arguments_must_match) {
    GUI gui;
    gui.AddDropDown<int>("dd");
    gui.AddList<int>("list");
    CHECK_THROWS_AS(gui.GetDropDown<float>("dd"), std::runtime_error);
    CHECK_THROWS_AS(gui.GetList<float>("list"), std::runtime_error);
}

TEST(gui_error_messages_name_the_culprits) {
    GUI gui;
    gui.ID = "main menu";
    gui.AddItem<MockWidget>("thing");
    const std::string wrongType = MessageOf([&] { gui.GetLabel("thing"); });
    CHECK(Contains(wrongType, "main menu"));
    CHECK(Contains(wrongType, "thing"));
    CHECK(Contains(wrongType, "Label"));
    const std::string customType = MessageOf([&] { gui.GetItem<MinimalWidget>("thing"); });
    CHECK(Contains(customType, "MinimalWidget"));
    const std::string missing = MessageOf([&] { gui.GetItem<MockWidget>("ghost"); });
    CHECK(Contains(missing, "main menu"));
    CHECK(Contains(missing, "ghost"));
    CHECK(Contains(MessageOf([&] { gui.AddItem<MockWidget>("thing"); }), "thing"));
    CHECK(Contains(MessageOf([&] { gui.RemoveItem("ghost"); }), "ghost"));
}

TEST(gui_recognises_containers) {
    GUI gui;
    gui.AddVBox("vbox");
    gui.AddHBox("hbox");
    gui.AddWorkspace("workspace");
    gui.AddAnchorPane("pane");
    gui.AddItem<MockContainer>("custom");
    for (const char* id : {"vbox", "hbox", "workspace", "pane", "custom"}) CHECK(gui.IsItemContainer(id));
    gui.AddItem<MockWidget>("mock");
    gui.AddRadioGroup("group"); // owns its buttons, isn't a Container
    gui.AddList<int>("list");
    for (const char* id : {"mock", "group", "list"}) CHECK(!gui.IsItemContainer(id));
    CHECK(!GUI::IsContainer(nullptr));
    CHECK_THROWS_AS(gui.IsItemContainer("nope"), std::out_of_range);
}

// --- removing ---------------------------------------------------------------

TEST(gui_removes_by_id_and_by_pointer) {
    GUI gui;
    gui.AddItem<MockWidget>("a");
    auto* b = gui.AddItem<MockWidget>("b");
    gui.AddItem<MockWidget>("c");
    gui.RemoveItem("a");
    gui.RemoveItem(b);
    CHECK(!gui.HasItem("a"));
    CHECK(!gui.HasItem("b"));
    CHECK_EQ(DrawOrder(gui), "c");
}

TEST(gui_remove_rejects_what_it_does_not_own) {
    GUI gui, other;
    gui.AddItem<MockWidget>("a");
    auto* foreign = other.AddItem<MockWidget>("a"); // same ID, different GUI
    auto* stranger = other.AddItem<MockWidget>("b");
    CHECK_THROWS_AS(gui.RemoveItem("nope"), std::out_of_range);
    CHECK_THROWS_AS(gui.RemoveItem(""), std::out_of_range);
    CHECK_THROWS_AS(gui.RemoveItem(static_cast<fx::Item*>(nullptr)), std::invalid_argument);
    CHECK_THROWS_AS(gui.RemoveItem(foreign), std::out_of_range);
    CHECK_THROWS_AS(gui.RemoveItem(stranger), std::out_of_range);
    CHECK(gui.HasItem("a"));
    CHECK(other.HasItem("a"));
}

TEST(gui_cannot_remove_twice) {
    GUI gui;
    gui.AddItem<MockWidget>("a");
    gui.RemoveItem("a");
    CHECK_THROWS_AS(gui.RemoveItem("a"), std::out_of_range);
}

TEST(gui_remove_accepts_the_items_own_id) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    auto* box = gui.AddItem<MockContainer>("box");
    box->AddItem(a);
    gui.RemoveItem(a->GetID()); // a reference into the item being removed
    CHECK(!gui.HasItem("a"));
    CHECK_EQ(box->ChildCount(), 0u);
    Frames(gui);
}

TEST(gui_removed_item_is_destroyed_by_the_next_frame) {
    const int before = MockWidget::alive;
    GUI gui;
    gui.AddItem<MockWidget>("a");
    gui.AddItem<MockWidget>("b");
    gui.RemoveItem("a");
    Frames(gui);
    CHECK_EQ(MockWidget::alive - before, 1);
}

TEST(gui_removed_item_leaves_every_container) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    auto* b = gui.AddItem<MockWidget>("b");
    auto* custom = gui.AddItem<MockContainer>("custom");
    auto* vbox = gui.AddVBox("vbox");
    vbox->MakeInvisible(); // it would draw
    for (fx::Container* c : {static_cast<fx::Container*>(custom), static_cast<fx::Container*>(vbox)}) {
        c->AddItem(a);
        c->AddItem(b);
    }
    a->MakeVisible();
    b->MakeVisible();
    gui.RemoveItem("a");
    CHECK(!custom->IsIDTaken("a"));
    CHECK(!vbox->IsIDTaken("a"));
    CHECK(custom->IsIDTaken("b"));
    CHECK(vbox->IsIDTaken("b"));
    Frames(gui, 2); // both rearrange, neither may touch a
    CHECK_EQ(custom->arranged, 1);
}

TEST(gui_removing_a_container_keeps_its_children) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    auto* outer = gui.AddItem<MockContainer>("outer");
    auto* inner = gui.AddItem<MockContainer>("inner");
    inner->AddItem(a);
    outer->AddItem(inner);
    gui.RemoveItem(inner);
    CHECK(gui.GetItem<MockWidget>("a") == a);
    CHECK_EQ(outer->ChildCount(), 0u);
    CHECK_EQ(DrawOrder(gui), "outer a");
}

// --- Close and lifetime -------------------------------------------------------

TEST(gui_close_destroys_everything_and_resets) {
    const int before = MockWidget::alive;
    GUI gui;
    gui.AddItem<MockWidget>("a");
    gui.AddItem<MockWidget>();
    gui.AddItem<MockWidget>("removed");
    gui.RemoveItem("removed");
    gui.Close();
    CHECK_EQ(MockWidget::alive, before);
    CHECK(gui.GetItemsIDs().empty());
    CHECK_EQ(gui.GetTotalItemCount("MockWidget"), 0u);
    CHECK_THROWS_AS(gui.GetItem<MockWidget>("a"), std::out_of_range);
}

TEST(gui_is_usable_after_close) {
    GUI gui;
    gui.AddItem<MockWidget>("a");
    Frames(gui);
    gui.Close();
    Frames(gui);
    gui.Close(); // twice is fine
    int moved = 0;
    auto* a = gui.AddItem<MockWidget>("a");
    CHECK_EQ(gui.AddItem<MockWidget>()->GetID(), "GUI_AUTO_MockWidget_1");
    a->onMove.Set([&] { ++moved; });
    Frames(gui);
    a->SetX(5.0f);
    CHECK_EQ(DrawOrder(gui), "a GUI_AUTO_MockWidget_1");
    CHECK_EQ(moved, 1);
}

TEST(gui_close_with_armed_callbacks_runs_none) {
    int fired = 0;
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    a->onPoke.Set([&] { ++fired; });
    Frames(gui);
    a->Poke();
    gui.Close();
    gui.AddItem<MockWidget>("a");
    Frames(gui, 2);
    CHECK_EQ(fired, 0);
}

TEST(gui_destructor_destroys_items) {
    const int before = MockWidget::alive;
    {
        GUI gui;
        auto* box = gui.AddItem<MockContainer>("box");
        for (int i = 0; i < 50; ++i) box->AddItem(gui.AddItem<MockWidget>());
        CHECK_EQ(MockWidget::alive - before, 50);
    }
    CHECK_EQ(MockWidget::alive, before);
}

TEST(gui_empty_gui_runs) {
    GUI gui;
    Frames(gui, 3);
    gui.SortOrder();
    gui.SetGlobalPrimaryColour(RED);
    gui.Close();
    CHECK(gui.GetItemsIDs().empty());
}

// --- the frame ------------------------------------------------------------------

TEST(gui_frame_runs_passive_action_then_draws_once) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    Frames(gui, 3);
    CHECK_EQ(a->passive, 3);
    CHECK_EQ(a->drawn, 3);
    CHECK_EQ(a->hoverActions, 0);
    CHECK_EQ(a->focusActions, 0);
    CHECK(a->lastDelta >= 0.0f);
}

TEST(gui_inactive_items_are_drawn_but_do_nothing) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    a->Focus();
    a->MakeInactive();
    Frames(gui);
    CHECK_EQ(a->drawn, 1);
    CHECK_EQ(a->passive, 0);
    CHECK_EQ(a->focusActions, 0);
    a->MakeActive();
    Frames(gui);
    CHECK_EQ(a->passive, 1);
    CHECK_EQ(a->focusActions, 1);
}

TEST(gui_invisible_items_act_but_are_not_drawn) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    a->MakeInvisible();
    Frames(gui);
    CHECK_EQ(a->drawn, 0);
    CHECK_EQ(a->passive, 1);
    a->Hide();
    Frames(gui);
    CHECK_EQ(a->drawn, 0);
    CHECK_EQ(a->passive, 1);
    a->Show();
    Frames(gui);
    CHECK_EQ(a->drawn, 1);
    CHECK_EQ(a->passive, 2);
}

TEST(gui_focused_item_acts_every_frame) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    auto* b = gui.AddItem<MockWidget>("b");
    a->Focus();
    Frames(gui, 3);
    CHECK_EQ(a->focusActions, 3);
    CHECK_EQ(a->clickFocusActions, 0); // nobody clicked
    CHECK_EQ(b->focusActions, 0);
    a->Defocus();
    Frames(gui);
    CHECK_EQ(a->focusActions, 3);
}

// --- priorities -------------------------------------------------------------------

TEST(gui_equal_priorities_draw_in_order_of_adding) {
    GUI gui;
    for (const char* id : {"d", "a", "c", "b"}) gui.AddItem<MockWidget>(id);
    CHECK_EQ(DrawOrder(gui), "d a c b");
    gui.SortOrder();
    gui.SortOrder();
    CHECK_EQ(DrawOrder(gui), "d a c b");
}

TEST(gui_many_equal_priorities_keep_their_order) {
    GUI gui; // short lists come out in order even from an unstable sort
    std::string expected;
    for (int i = 0; i < 200; ++i) {
        const std::string id = std::to_string(i);
        gui.AddItem<MockWidget>(id);
        expected += (i == 0 ? "" : " ") + id;
    }
    CHECK_EQ(DrawOrder(gui), expected);
}

TEST(gui_lower_number_draws_later) {
    GUI gui;
    gui.AddItem<MockWidget>("top")->SetPriority(0);
    gui.AddItem<MockWidget>("bottom")->SetPriority(7);
    gui.AddItem<MockWidget>("middle");
    CHECK_EQ(DrawOrder(gui), "bottom middle top");
}

TEST(gui_direct_priority_change_needs_sort_order) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    gui.AddItem<MockWidget>("b");
    Frames(gui);
    a->SetPriority(1);
    gui.SortOrder();
    CHECK_EQ(DrawOrder(gui), "b a");
}

TEST(gui_containers_draw_under_their_children) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    gui.AddItem<MockContainer>("box")->AddItem(a); // added later, still underneath
    CHECK_EQ(DrawOrder(gui), "box a");
}

TEST(gui_set_highest_priority_ties_with_the_top) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    auto* b = gui.AddItem<MockWidget>("b");
    gui.AddItem<MockWidget>("c");
    b->SetPriority(1);
    gui.SetHighestPriority("a");
    CHECK_EQ(a->GetPriority(), 1u);
    CHECK_EQ(b->GetPriority(), 1u);
}

TEST(gui_set_above_highest_priority_goes_on_top) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    auto* b = gui.AddItem<MockWidget>("b");
    auto* c = gui.AddItem<MockWidget>("c");
    gui.SetAboveHighestPriority("a");
    CHECK_EQ(a->GetPriority(), 2u);
    CHECK_EQ(DrawOrder(gui), "b c a");
    gui.SetAboveHighestPriority("b");
    gui.SetAboveHighestPriority("c"); // both before any frame sorts
    CHECK_EQ(b->GetPriority(), 1u);
    CHECK_EQ(c->GetPriority(), 0u);
    CHECK_EQ(DrawOrder(gui), "a b c");
}

TEST(gui_set_above_highest_priority_stops_at_zero) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    auto* b = gui.AddItem<MockWidget>("b");
    a->SetPriority(0);
    gui.SetAboveHighestPriority("b");
    CHECK_EQ(b->GetPriority(), 0u);
    gui.SetAboveHighestPriority("b");
    gui.SetHighestPriority("b");
    CHECK_EQ(b->GetPriority(), 0u);
    CHECK_EQ(a->GetPriority(), 0u);
}

TEST(gui_set_lowest_and_below_lowest_priority) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    auto* b = gui.AddItem<MockWidget>("b");
    auto* c = gui.AddItem<MockWidget>("c");
    a->SetPriority(6);
    gui.SetLowestPriority("b");
    CHECK_EQ(b->GetPriority(), 6u);
    gui.SetBelowLowestPriority("c");
    CHECK_EQ(c->GetPriority(), 7u);
    CHECK_EQ(DrawOrder(gui), "c a b");
    gui.SetBelowLowestPriority("b");
    CHECK_EQ(b->GetPriority(), 8u);
    CHECK_EQ(DrawOrder(gui), "b c a");
}

TEST(gui_priority_methods_reject_unknown_ids) {
    GUI gui;
    gui.AddItem<MockWidget>("a");
    CHECK_THROWS_AS(gui.SetHighestPriority("nope"), std::out_of_range);
    CHECK_THROWS_AS(gui.SetAboveHighestPriority("nope"), std::out_of_range);
    CHECK_THROWS_AS(gui.SetLowestPriority("nope"), std::out_of_range);
    CHECK_THROWS_AS(gui.SetBelowLowestPriority("nope"), std::out_of_range);
}

TEST(gui_order_survives_removal) {
    GUI gui;
    for (const char* id : {"a", "b", "c", "d"}) gui.AddItem<MockWidget>(id);
    gui.SetAboveHighestPriority("a");
    Frames(gui);
    gui.RemoveItem("c");
    CHECK_EQ(DrawOrder(gui), "b d a");
}

TEST(gui_priority_changed_in_a_callback_applies_the_same_frame) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    gui.AddItem<MockWidget>("b");
    Frames(gui);
    a->onPoke.Set([&] { gui.SetAboveHighestPriority("a"); });
    a->Poke();
    CHECK_EQ(DrawOrder(gui), "b a");
}

// --- global settings ------------------------------------------------------------

TEST(gui_sets_primary_colour_of_existing_items) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    auto* label = gui.AddLabel("label");
    gui.SetGlobalPrimaryColour(RED);
    CHECK_EQ(int(a->colour.GetColour().r), int(RED.r));
    CHECK_EQ(int(label->colour.GetColour().g), int(RED.g));
    gui.SetGlobalPrimaryColour(fx::Colour(BLUE));
    CHECK_EQ(int(a->colour.GetColour().b), int(BLUE.b));
    gui.SetGlobalPrimaryColour(std::string("GREEN"));
    CHECK_EQ(int(a->colour.GetColour().g), int(GREEN.g));
    const int later = int(gui.AddItem<MockWidget>("later")->colour.GetColour().g);
    gui.Close();
    CHECK_EQ(later, int(gui.AddItem<MockWidget>("fresh")->colour.GetColour().g)); // new items keep the default
}

TEST(gui_rejects_bad_colour_names) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    a->colour.SetColour(RED);
    CHECK_THROWS_AS(gui.SetGlobalPrimaryColour(std::string("")), std::invalid_argument);
    CHECK_THROWS_AS(gui.SetGlobalPrimaryColour(std::string("not a colour")), std::out_of_range);
    CHECK_EQ(int(a->colour.GetColour().r), int(RED.r));
}

TEST(gui_sets_every_font) {
    GUI gui;
    auto* label = gui.AddLabel("label");
    auto* chart = gui.AddPieChart("chart");
    auto* spinner = gui.AddEditableSpinner("spinner");
    auto* group = gui.AddRadioGroup("group");
    group->AddButton("option");
    std::vector<fx::Item*> parts;
    group->GetParts(parts);

    fx::Font font(33.0f);
    font.colour.SetColour(RED);
    gui.SetGlobalFont(font);

    CHECK(label->font == font);
    CHECK(chart->font == font);
    CHECK(spinner->font == font);
    CHECK(spinner->incrementButton.font == font);
    CHECK(spinner->editArea.font == font);
    CHECK(dynamic_cast<fx::TextItem*>(parts.at(0))->font == font);
}

TEST(gui_global_font_changes_only_set_overrides) {
    GUI gui;
    auto* dropdown = gui.AddDropDown<std::string>("dropdown");
    auto* field = gui.AddTextField("field");
    dropdown->list.font.SetFont(fx::Font(12.0f));

    const fx::Font font(33.0f);
    gui.SetGlobalFont(font);

    CHECK(dropdown->font == font);
    CHECK(!dropdown->header.font.IsOverridden());
    CHECK(dropdown->list.font.GetOverride() == font);
    CHECK(!field->promptFont.IsOverridden());
    CHECK(field->promptColour == fx::Colour(GRAY)); // global font's colour is not the prompt's
}

TEST(gui_global_font_keeps_owners) {
    GUI gui;
    auto* label = gui.AddLabel("label");
    gui.SetGlobalFont(fx::Font(33.0f));
    try {
        label->font.SetFontSize(-1.0f);
        CHECK(false);
    } catch (const std::invalid_argument& e) {
        CHECK(std::string(e.what()).starts_with("In Label label in Font font: "));
    }
}

TEST(gui_global_fit_to_text_leaves_fixed_sizes) {
    GUI gui;
    auto* button = gui.AddButton("button");
    auto* fixed = gui.AddLabel("fixed");
    auto* field = gui.AddTextField("field"); // doesn't expand by default
    button->SetWidth(500.0f);
    button->SetHeight(300.0f);
    fixed->DoNotExpandToTextAutomatically();
    fixed->SetWidth(730.0f);
    const float fieldWidth = field->GetWidth();

    gui.GlobalFitToText();

    const float fittedWidth = button->GetWidth();
    const float fittedHeight = button->GetHeight();
    CHECK(fittedWidth < 500.0f);
    CHECK(fittedHeight < 300.0f);
    button->FitToText();
    CHECK_EQ(button->GetWidth(), fittedWidth);
    CHECK_EQ(button->GetHeight(), fittedHeight);
    CHECK_EQ(fixed->GetWidth(), 730.0f);
    CHECK_EQ(field->GetWidth(), fieldWidth);
}

TEST(gui_global_border_changes_only_what_is_given) {
    GUI gui;
    auto* label = gui.AddLabel("label");
    label->border.colour.SetColour(RED);

    gui.SetGlobalBorder(5);
    CHECK_EQ(label->border.GetThickness(), 5.0f);
    CHECK(label->border.colour == fx::Colour(RED));

    gui.SetGlobalBorder(3.0f, BLUE);
    CHECK_EQ(label->border.GetThickness(), 3.0f);
    CHECK(label->border.colour == fx::Colour(BLUE));

    fx::Border expected;
    const auto draw = [](const fx::Border&, float, float, float, float) {};
    expected.SetThickness(2.0f);
    expected.colour.SetColour(GREEN);
    expected.SetDrawingMethod(draw);
    gui.SetGlobalBorder(2.0f, GREEN, draw);
    CHECK(label->border == expected);

    gui.SetGlobalBorder(4.0f); // keeps the drawing method too
    expected.SetThickness(4.0f);
    CHECK(label->border == expected);

    gui.SetGlobalBorder(fx::Border()); // whole border replaces everything
    CHECK(label->border == fx::Border());
}

TEST(gui_global_border_leaves_other_borders) {
    GUI gui;
    auto* box = gui.AddCheckBox("box");
    auto* spinner = gui.AddSpinner("spinner");
    const fx::Border clickBorder = box->clickBorder;
    const fx::Border showBorder = spinner->showBorder;
    const fx::Border buttonBorder = spinner->incrementButton.border;

    gui.SetGlobalBorder(7.0f, RED);

    CHECK_EQ(box->border.GetThickness(), 7.0f);
    CHECK_EQ(spinner->border.GetThickness(), 7.0f);
    CHECK(box->clickBorder == clickBorder);
    CHECK(spinner->showBorder == showBorder);
    CHECK(spinner->incrementButton.border == buttonBorder);
}

TEST(gui_global_border_rejects_negative_thickness) {
    GUI gui;
    auto* label = gui.AddLabel("label");
    CHECK_THROWS_AS(gui.SetGlobalBorder(-1.0f, RED), std::invalid_argument);
    CHECK_EQ(label->border.GetThickness(), 0.0f);
    CHECK(label->border.colour == fx::Colour(BLACK));
}

TEST(gui_sets_every_number_format) {
    GUI gui;
    auto* field = gui.AddNumericField("field");
    auto* spinner = gui.AddSpinner("spinner");
    auto* editable = gui.AddEditableSpinner("editable");
    editable->SetValue(1.23f);

    const fx::NumberFormat format(1);
    gui.SetGlobalNumberFormat(format);

    CHECK(field->numberFormat == format);
    CHECK(spinner->numberFormat == format);
    CHECK(editable->numberFormat == format);
    editable->DoPassiveAction(0.0f);
    CHECK_EQ(editable->editArea.GetText(), std::string("1.2")); // noticed the change and refreshed its text
}

TEST(gui_sets_a_callback_everywhere) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    auto* field = gui.AddTextField("field");
    std::vector<fx::Item*> clicked;
    int submitted = 0;

    gui.SetGlobalCallback("onClick", [&clicked](fx::Item* item) { clicked.push_back(item); });
    gui.SetGlobalCallback("onSubmit", [&submitted]() { submitted++; });

    a->onClick.Arm();
    a->onClick.Do();
    field->onClick.Arm();
    field->onClick.Do();
    field->onSubmit.Arm();
    field->onSubmit.Do();
    CHECK(clicked == std::vector<fx::Item*>({a, field}));
    CHECK_EQ(submitted, 1);
    CHECK(!a->onChange.IsSet()); // other callbacks stay as they were

    gui.SetGlobalCallback("onClick", std::function<void(fx::Item*)>());
    CHECK(!a->onClick.IsSet());
    gui.SetGlobalCallback("onSubmit", std::function<void()>());
    CHECK(!field->onSubmit.IsSet());
}

TEST(gui_global_callback_leaves_parts_alone) {
    GUI gui;
    auto* spinner = gui.AddSpinner("spinner");
    int clicks = 0;
    gui.SetGlobalCallback("onClick", [&clicks]() { clicks++; });

    const float before = spinner->GetValue();
    spinner->incrementButton.onClick.Arm();
    spinner->incrementButton.onClick.Do();
    CHECK(spinner->GetValue() > before); // still increments
    CHECK_EQ(clicks, 0);
    spinner->onClick.Arm();
    spinner->onClick.Do();
    CHECK_EQ(clicks, 1);
}

TEST(gui_global_callback_with_unknown_name_sets_nothing) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    gui.SetGlobalCallback("onClck", []() {});
    CHECK(!a->onClick.IsSet());
}

TEST(gui_global_coordinate_base_flag) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    CHECK(!gui.IsGlobalScreenBased());
    gui.SetGlobalScreenBased();
    CHECK(gui.IsGlobalScreenBased());
    CHECK(!a->IsScreenBased()); // an override, the items keep their own setting
    gui.SetGlobalWorldBased();
    CHECK(!gui.IsGlobalScreenBased());
    gui.SetGlobalCoordinateBase(true);
    CHECK(gui.IsGlobalScreenBased());
    gui.SetGlobalCoordinateBase(false);
    CHECK(!gui.IsGlobalScreenBased());
}

// --- callbacks --------------------------------------------------------------------

TEST(callback_arms_only_when_set) {
    fx::Callback callback;
    callback.Arm();
    CHECK(!callback.IsSet());
    CHECK(!callback.IsArmed());
    callback.Do(); // nothing to do
    int fired = 0;
    callback.Set([&] { ++fired; });
    callback.Do(); // not armed
    CHECK_EQ(fired, 0);
    callback.Arm();
    callback.Arm();
    CHECK(callback.IsArmed());
    callback.Do();
    callback.Do();
    CHECK_EQ(fired, 1);
}

TEST(callback_disarm_cancels) {
    fx::Callback callback(nullptr, "named");
    CHECK_EQ(callback.GetID(), "named");
    int fired = 0;
    callback.Set([&] { ++fired; });
    callback.Arm();
    callback.Disarm();
    callback.Do();
    CHECK_EQ(fired, 0);
    callback.Get()(); // a copy of the function, callable on its own
    CHECK_EQ(fired, 1);
}

TEST(callback_clear_unsets) {
    fx::Callback callback;
    int fired = 0;
    callback.Set([&] { ++fired; });
    callback.Arm();
    callback.Clear();
    CHECK(!callback.IsSet());
    callback.Do();
    CHECK_EQ(fired, 0);
    callback.Arm();
    callback.Set([&] { ++fired; });
    callback.Do(); // nothing has armed this one
    CHECK_EQ(fired, 0);
}

TEST(callback_clear_disarms) {
    fx::Callback callback;
    int fired = 0;
    callback.Set([] {});
    callback.Arm();
    callback.Clear();
    CHECK(!callback.IsArmed());
    callback.Set([&] { ++fired; });
    callback.Do();
    CHECK_EQ(fired, 0);
}

TEST(callback_can_replace_and_clear_itself) {
    fx::Callback callback;
    std::string log;
    // The capture is long enough to live on the heap, so running a freed
    // function would show up under AddressSanitizer.
    const std::string payload(100, 'x');
    callback.Set([&callback, &log, payload] {
        callback.Set([&callback, &log, payload] {
            callback.Clear();
            log += "2:" + std::to_string(payload.size()) + " ";
        });
        log += "1:" + std::to_string(payload.size()) + " ";
    });
    for (int i = 0; i < 3; ++i) { callback.Arm(); callback.Do(); }
    CHECK_EQ(log, "1:100 2:100 ");
}

TEST(gui_callbacks_wait_for_do_ui) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    int fired = 0;
    a->onMove.Set([&] { ++fired; });
    Frames(gui);
    a->SetX(5.0f);
    CHECK(a->HasArmedCallbacks());
    CHECK_EQ(fired, 0);
    Frames(gui);
    CHECK_EQ(fired, 1);
    CHECK(!a->HasArmedCallbacks());
    Frames(gui, 3);
    CHECK_EQ(fired, 1);
}

TEST(gui_changes_before_the_first_frame_fire_nothing) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    int fired = 0;
    a->onMove.Set([&] { ++fired; });
    a->onResize.Set([&] { ++fired; });
    a->onFocus.Set([&] { ++fired; });
    a->onPoke.Set([&] { ++fired; }); // a callback Item doesn't know is no exception
    a->SetXY(5.0f);
    a->SetDimensions(5.0f);
    a->Focus();
    a->Poke();
    Frames(gui, 2);
    CHECK_EQ(fired, 0);
    CHECK_NEAR(a->GetX(), 5.0, 0.001); // the changes themselves stay
    CHECK(a->IsFocused());
    a->SetX(6.0f);
    Frames(gui);
    CHECK_EQ(fired, 1);
}

TEST(gui_first_frame_is_counted_per_item) {
    GUI gui;
    int fired = 0;
    auto* old = gui.AddItem<MockWidget>("old");
    old->onMove.Set([&] { fired += 1; });
    Frames(gui);
    auto* fresh = gui.AddItem<MockWidget>("new");
    fresh->onMove.Set([&] { fired += 100; });
    old->SetX(5.0f);
    fresh->SetX(5.0f);
    Frames(gui);
    CHECK_EQ(fired, 1);
    fresh->SetX(6.0f);
    Frames(gui);
    CHECK_EQ(fired, 101);
}

TEST(gui_item_set_up_in_a_callback_fires_nothing) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    Frames(gui);
    int fired = 0;
    a->onPoke.Set([&] {
        auto* b = gui.AddItem<MockWidget>("b");
        b->onMove.Set([&] { ++fired; });
        b->SetX(5.0f);
    });
    a->Poke();
    Frames(gui, 3);
    CHECK_EQ(fired, 0);
    gui.GetItem<MockWidget>("b")->SetX(6.0f);
    Frames(gui);
    CHECK_EQ(fired, 1);
}

TEST(gui_changes_made_during_the_first_frame_fire) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    int fired = 0;
    a->onMove.Set([&] { ++fired; });
    a->duringPassive = [&] { a->SetX(5.0f); }; // the GUI is already running by then
    Frames(gui, 2);
    CHECK_EQ(fired, 1);
}

TEST(gui_many_changes_fire_once) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    int moved = 0, resized = 0;
    a->onMove.Set([&] { ++moved; });
    a->onResize.Set([&] { ++resized; });
    Frames(gui);
    for (int i = 1; i < 10; ++i) {
        a->SetXY(float(i));
        a->SetDimensions(float(i));
    }
    Frames(gui);
    CHECK_EQ(moved, 1);
    CHECK_EQ(resized, 1);
}

TEST(gui_setting_the_same_value_fires_nothing) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    int fired = 0;
    a->onMove.Set([&] { ++fired; });
    a->onResize.Set([&] { ++fired; });
    a->onFocus.Set([&] { ++fired; });
    Frames(gui);
    a->SetXY(a->GetX(), a->GetY());
    a->SetDimensions(a->GetWidth(), a->GetHeight());
    Frames(gui);
    CHECK_EQ(fired, 0);
    a->Focus();
    a->Focus();
    Frames(gui);
    CHECK_EQ(fired, 1);
}

TEST(gui_fires_every_base_callback) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    std::unordered_map<std::string, int> fired;
    fx::Callback* const all[] = {&a->onClick, &a->onMove, &a->onChange, &a->onFocus, &a->onResize, &a->onHover, &a->onDehover};
    for (fx::Callback* c : all) c->Set([&fired, c] { ++fired[c->GetID()]; });
    Frames(gui);
    for (fx::Callback* c : all) c->Arm();
    Frames(gui, 2);
    for (const char* name : {"onClick", "onMove", "onChange", "onFocus", "onResize", "onHover", "onDehover"}) {
        CHECK_EQ(std::string(name) + std::to_string(fired[name]), std::string(name) + "1");
    }
    CHECK_EQ(fired.size(), 7u);
}

TEST(gui_callbacks_set_after_the_change_do_not_fire) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    int fired = 0;
    Frames(gui);
    a->SetX(5.0f);
    a->onMove.Set([&] { ++fired; });
    Frames(gui);
    CHECK_EQ(fired, 0);
}

TEST(gui_disarmed_callbacks_do_not_fire) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    int fired = 0;
    a->onMove.Set([&] { ++fired; });
    a->onPoke.Set([&] { ++fired; });
    Frames(gui);
    a->SetX(5.0f);
    a->Poke();
    a->DisarmCallbacks();
    Frames(gui);
    CHECK_EQ(fired, 0);
}

TEST(gui_inactive_and_invisible_items_still_fire) {
    GUI gui;
    int fired = 0;
    for (const char* id : {"inactive", "invisible"}) gui.AddItem<MockWidget>(id)->onMove.Set([&] { ++fired; });
    gui.GetItem<MockWidget>("inactive")->MakeInactive();
    gui.GetItem<MockWidget>("invisible")->MakeInvisible();
    Frames(gui);
    for (const char* id : {"inactive", "invisible"}) gui.GetItem<MockWidget>(id)->SetX(9.0f);
    Frames(gui);
    CHECK_EQ(fired, 2);
}

TEST(gui_callback_rearming_itself_fires_once_a_frame) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    int fired = 0;
    a->onMove.Set([&] { ++fired; a->SetX(a->GetX() + 1.0f); });
    Frames(gui);
    a->SetX(1.0f);
    Frames(gui, 5);
    CHECK_EQ(fired, 5); // not an endless loop, and not lost either
}

TEST(gui_callbacks_arming_other_items_both_ways) {
    GUI gui;
    auto* first = gui.AddItem<MockWidget>("first");
    auto* second = gui.AddItem<MockWidget>("second");
    int fired = 0;
    for (auto [from, to] : {std::pair{first, second}, std::pair{second, first}}) {
        from->onMove.Set([to = to] { to->Poke(); });
        to->onPoke.Set([&] { ++fired; });
    }
    Frames(gui);
    first->SetX(5.0f);
    Frames(gui, 2); // whether it's this frame or the next depends on the order
    CHECK_EQ(fired, 1);
    second->SetX(5.0f);
    Frames(gui, 2);
    CHECK_EQ(fired, 2);
    Frames(gui, 3);
    CHECK_EQ(fired, 2);
}

TEST(gui_callback_can_add_items) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    a->onPoke.Set([&] { for (int i = 0; i < 100; ++i) gui.AddItem<MockWidget>(); }); // enough to reallocate
    int after = 0;
    auto* b = gui.AddItem<MockWidget>("b");
    b->onPoke.Set([&] { ++after; });
    Frames(gui);
    a->Poke();
    b->Poke();
    drawLog.clear();
    Frames(gui);
    CHECK_EQ(drawLog.size(), 102u); // new ones are drawn right away
    CHECK_EQ(after, 1);
}

TEST(gui_callback_can_remove_its_own_item) {
    const int before = MockWidget::alive;
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    const std::string payload(100, 'x');
    size_t seen = 0;
    int aliveInside = 0;
    a->onMove.Set([&gui, &seen, &aliveInside, before, payload] {
        gui.RemoveItem("a");
        seen = payload.size();
        aliveInside = MockWidget::alive - before;
    });
    int late = 0;
    a->onPoke.Set([&] { ++late; });
    Frames(gui);
    a->SetX(5.0f);
    a->Poke();
    CHECK_EQ(DrawOrder(gui), "");
    CHECK_EQ(seen, 100u);
    CHECK_EQ(aliveInside, 1);            // kept until its callbacks are done
    CHECK_EQ(MockWidget::alive, before); // and no longer
    CHECK_EQ(late, 0);                   // the rest got cancelled
    CHECK(!gui.HasItem("a"));
}

TEST(gui_item_removed_by_a_callback_does_not_fire) {
    for (const bool removerFirst : {true, false}) {
        GUI gui;
        auto* remover = gui.AddItem<MockWidget>("remover");
        auto* victim = gui.AddItem<MockWidget>("victim");
        if (!removerFirst) gui.SetAboveHighestPriority("remover");
        int fired = 0;
        remover->onPoke.Set([&] { gui.RemoveItem("victim"); });
        victim->onPoke.Set([&] { ++fired; });
        Frames(gui);
        remover->Poke();
        victim->Poke();
        Frames(gui, 2);
        CHECK_EQ(fired, removerFirst ? 0 : 1);
        CHECK(!gui.HasItem("victim"));
    }
}

TEST(gui_callback_can_remove_every_item) {
    const int before = MockWidget::alive;
    GUI gui;
    for (int i = 0; i < 20; ++i) {
        auto* item = gui.AddItem<MockWidget>();
        item->onPoke.Set([&] { for (const auto& id : gui.GetItemsIDs()) gui.RemoveItem(id); });
    }
    Frames(gui);
    for (const auto& id : gui.GetItemsIDs()) gui.GetItem<MockWidget>(id)->Poke();
    CHECK_EQ(DrawOrder(gui), "");
    CHECK_EQ(MockWidget::alive, before);
}

TEST(gui_callback_can_remove_its_container) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    auto* box = gui.AddItem<MockContainer>("box");
    box->AddItem(a);
    box->onMove.Set([] {});
    Frames(gui);
    a->onPoke.Set([&] { gui.RemoveItem("box"); gui.RemoveItem("a"); });
    box->SetX(50.0f);
    a->Poke();
    Frames(gui, 2);
    CHECK(gui.GetItemsIDs().empty());
}

TEST(gui_callback_can_replace_its_item_under_the_same_id) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    int oldFired = 0, newFired = 0;
    MockWidget* replacement = nullptr;
    a->onPoke.Set([&] {
        ++oldFired;
        gui.RemoveItem("a");
        replacement = gui.AddItem<MockWidget>("a");
        replacement->onPoke.Set([&] { ++newFired; });
    });
    Frames(gui);
    a->Poke();
    Frames(gui, 2);
    CHECK_EQ(oldFired, 1);
    CHECK_EQ(newFired, 0); // the old one's armed callback didn't move over
    CHECK(gui.GetItem<MockWidget>("a") == replacement);
    replacement->Poke();
    Frames(gui);
    CHECK_EQ(newFired, 1);
}

TEST(gui_survives_a_throwing_callback) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    auto* b = gui.AddItem<MockWidget>("b");
    int fired = 0;
    a->onPoke.Set([&] { gui.RemoveItem("a"); throw std::logic_error("boom"); });
    b->onPoke.Set([&] { ++fired; });
    Frames(gui);
    a->Poke();
    b->Poke();
    CHECK_THROWS_AS(Frames(gui), std::logic_error); // reaches the caller
    Frames(gui, 2);
    CHECK_EQ(fired, 1); // late, but exactly once
    CHECK(!gui.HasItem("a"));
}

TEST(gui_callbacks_of_two_guis_do_not_mix) {
    GUI one, two;
    int fired = 0;
    auto* a = one.AddItem<MockWidget>("a");
    auto* b = two.AddItem<MockWidget>("a");
    a->onPoke.Set([&] { fired += 1; });
    b->onPoke.Set([&] { fired += 100; });
    Frames(one);
    Frames(two);
    a->Poke();
    Frames(two);
    CHECK_EQ(fired, 0);
    Frames(one);
    CHECK_EQ(fired, 1);
    a->onPoke.Set([&] { two.RemoveItem("a"); });
    a->Poke();
    b->Poke();
    Frames(one);
    Frames(two);
    CHECK_EQ(fired, 1);
}

TEST(gui_text_callbacks_fire_once_through_the_gui) {
    GUI gui;
    auto* label = gui.AddLabel("label");
    label->DoNotExpandToTextAutomatically(); // measuring needs a window
    label->MakeInvisible();
    int changed = 0;
    label->onChange.Set([&] { ++changed; });
    Frames(gui);
    label->SetText("one");
    label->SetText("two");
    Frames(gui);
    CHECK_EQ(changed, 1);
    label->SetText("two");
    Frames(gui);
    CHECK_EQ(changed, 1);
}

// --- custom widgets -----------------------------------------------------------------

TEST(custom_widget_works_like_a_builtin) {
    GUI gui;
    auto* a = gui.AddItem<MinimalWidget>("a");
    CHECK(gui.GetItem<MinimalWidget>("a") == a);
    CHECK_EQ(a->GetFxID(), MinimalWidget::GetClassID());
    CHECK_NEAR(a->GetWidth(), 200.0, 0.001); // Item's defaults
    CHECK_NEAR(a->GetHeight(), 100.0, 0.001);
    CHECK_EQ(a->GetPriority(), 3u);
    CHECK_THROWS_AS(gui.GetItem<MockWidget>("a"), std::runtime_error);
    CHECK_THROWS_AS(gui.GetLabel("a"), std::runtime_error);
    Frames(gui);
    gui.RemoveItem(a);
    CHECK(!gui.HasItem("a"));
}

TEST(custom_widget_without_fxid_is_rejected) {
    GUI gui;
    CHECK_THROWS_AS(gui.AddItem<NamelessButton>(), std::runtime_error);
    CHECK_THROWS_AS(gui.AddItem<NamelessButton>("named"), std::runtime_error);
    CHECK(gui.GetItemsIDs().empty());
    CHECK_EQ(gui.GetTotalItemCount(""), 0u);
    Frames(gui);
}

TEST(custom_widget_throwing_in_its_constructor_is_not_added) {
    GUI gui;
    CHECK_THROWS_AS(gui.AddItem<ExplodingWidget>("a"), std::logic_error);
    CHECK(!gui.HasItem("a"));
    CHECK_EQ(gui.GetTotalItemCount("MinimalWidget"), 0u);
    gui.AddItem<MinimalWidget>("a"); // the ID is still free
    Frames(gui);
}

TEST(custom_widget_callback_fires_through_the_gui) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    auto* b = gui.AddItem<MockWidget>("b");
    int fired = 0;
    a->onPoke.Set([&] { ++fired; });
    Frames(gui); // the callback list is cached by now
    a->Poke();
    b->Poke();
    Frames(gui, 2);
    CHECK_EQ(fired, 1);
}

TEST(custom_widget_callbacks_added_at_runtime_fire) {
    GUI gui;
    auto* a = gui.AddItem<DynamicWidget>("a");
    Frames(gui);
    int fired = 0;
    for (int i = 0; i < 10; ++i) {
        auto* extra = a->AddExtra();
        extra->Set([&] { ++fired; });
        extra->Arm();
    }
    Frames(gui, 2);
    CHECK_EQ(fired, 10);
    a->extras.back()->Arm();
    a->RemoveLastExtra(); // gone before it could run
    Frames(gui);
    CHECK_EQ(fired, 10);
}

TEST(custom_widget_callback_can_add_callbacks) {
    GUI gui;
    auto* a = gui.AddItem<DynamicWidget>("a");
    int fired = 0;
    a->onMove.Set([&] {
        for (int i = 0; i < 50; ++i) {
            auto* extra = a->AddExtra();
            extra->Set([&] { ++fired; });
            extra->Arm();
        }
        CHECK(a->HasArmedCallbacks()); // rebuilds the list that's being gone through
    });
    Frames(gui);
    a->SetX(5.0f);
    Frames(gui, 2);
    CHECK_EQ(fired, 50);
}

TEST(custom_widget_derived_from_a_builtin) {
    GUI gui;
    auto* fancy = gui.AddItem<FancyButton>();
    CHECK_EQ(fancy->GetID(), "GUI_AUTO_FancyButton_0");
    CHECK_EQ(gui.GetTotalItemCount("FancyButton"), 1u);
    CHECK_EQ(gui.GetTotalItemCount("Button"), 0u);
    CHECK(gui.GetButton(fancy->GetID()) == fancy);
    CHECK(gui.GetItem<FancyButton>(fancy->GetID()) == fancy);
    gui.AddButton("plain");
    CHECK_THROWS_AS(gui.GetItem<FancyButton>("plain"), std::runtime_error);
}

TEST(custom_widget_can_be_a_template) {
    GUI gui;
    gui.AddItem<TemplatedWidget<int>>("int")->value = 5;
    gui.AddItem<TemplatedWidget<std::string>>("string")->value = "five";
    CHECK_EQ(gui.GetItem<TemplatedWidget<int>>("int")->value, 5);
    CHECK_EQ(gui.GetItem<TemplatedWidget<std::string>>("string")->value, "five");
    CHECK_THROWS_AS(gui.GetItem<TemplatedWidget<int>>("string"), std::runtime_error);
    CHECK_EQ(gui.GetTotalItemCount("TemplatedWidget"), 2u);
}

TEST(custom_widget_lives_in_builtin_containers) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    auto* b = gui.AddItem<MockWidget>("b");
    auto* box = gui.AddVBox("box");
    box->AddItem(a);
    box->AddItem(b);
    box->Hide();
    CHECK(!a->IsVisible());
    CHECK(a->IsInactive());
    box->MakeActive(); // rearranges again, still doesn't draw
    Frames(gui);
    CHECK(b->GetY() >= a->GetY() + a->GetHeight());
}

TEST(custom_container_is_arranged_only_when_dirty) {
    GUI gui;
    auto* a = gui.AddItem<MockWidget>("a");
    auto* b = gui.AddItem<MockWidget>("b");
    auto* box = gui.AddItem<MockContainer>("box");
    CHECK_EQ(box->GetPriority(), 10u);
    Frames(gui, 2);
    CHECK_EQ(box->arranged, 0);
    box->AddItem(a);
    box->AddItem(b);
    Frames(gui, 3);
    CHECK_EQ(box->arranged, 1);
    CHECK_NEAR(b->GetX(), 10.0, 0.001);
    box->SetXY(100.0f, 50.0f);
    Frames(gui, 3);
    CHECK_EQ(box->arranged, 2);
    CHECK_NEAR(b->GetX(), 110.0, 0.001);
    CHECK_NEAR(b->GetY(), 60.0, 0.001);
    gui.RemoveItem("a");
    Frames(gui);
    CHECK_EQ(box->arranged, 3);
    CHECK_NEAR(b->GetX(), 100.0, 0.001);
}

TEST(custom_container_moves_children_and_their_callbacks_fire) {
    GUI gui;
    auto* box = gui.AddItem<MockContainer>("box");
    int moved = 0;
    for (int i = 0; i < 3; ++i) {
        auto* child = gui.AddItem<MockWidget>();
        child->onMove.Set([&] { ++moved; });
        box->AddItem(child);
    }
    Frames(gui); // arranges them for the first time
    moved = 0;
    box->SetXY(40.0f);
    Frames(gui); // arranging happens before callbacks, so it's all in one frame
    CHECK_EQ(moved, 3);
}

TEST(custom_containers_nest) {
    GUI gui;
    auto* leaf = gui.AddItem<MockWidget>("leaf");
    auto* inner = gui.AddItem<MockContainer>("inner");
    auto* outer = gui.AddItem<MockContainer>("outer");
    inner->AddItem(leaf);
    outer->AddItem(inner);
    outer->SetXY(70.0f, 30.0f);
    Frames(gui, 2);
    CHECK_NEAR(leaf->GetX(), 70.0, 0.001);
    CHECK_NEAR(leaf->GetY(), 30.0, 0.001);
    outer->Hide();
    CHECK(!leaf->IsVisible());
}

// --- everything at once -----------------------------------------------------------

/// Random but repeatable: adds, removes, reorders and fires callbacks that
/// do the same, checking the GUI against a plain list after every frame.
TEST(gui_random_operations_stay_consistent) {
    const int before = MockWidget::alive;
    {
        GUI gui;
        std::mt19937 rng(12345);
        std::unordered_set<std::string> expected;
        size_t added = 0;
        int armed = 0, fired = 0;

        const auto pick = [&]() -> std::string {
            auto it = expected.begin();
            std::advance(it, rng() % expected.size());
            return *it;
        };
        const auto add = [&] {
            auto* item = gui.AddItem<MockWidget>();
            item->SetPriority(int(rng() % 6));
            expected.insert(item->GetID());
            ++added;
        };
        const auto remove = [&](const std::string& id) {
            gui.RemoveItem(id);
            expected.erase(id);
        };

        for (int step = 0; step < 3000; ++step) {
            const unsigned op = expected.size() < 3 ? 0u : rng() % 8;
            switch (op) {
                case 0: case 1: add(); break;
                case 2: remove(pick()); break;
                case 3: gui.SetAboveHighestPriority(pick()); break;
                case 4: gui.SetBelowLowestPriority(pick()); break;
                case 5: {
                    auto* item = gui.GetItem<MockWidget>(pick());
                    item->onPoke.Set([&] { ++fired; add(); });
                    item->Poke();
                    ++armed;
                    break;
                }
                case 6: {
                    const std::string id = pick();
                    auto* item = gui.GetItem<MockWidget>(id);
                    item->onPoke.Set([&, id] { ++fired; remove(id); });
                    item->Poke();
                    ++armed;
                    break;
                }
                default: break;
            }
            Frames(gui);
            drawLog.clear();
            Frames(gui); // whatever the callbacks added has had its first frame too

            CHECK_EQ(drawLog.size(), expected.size());
            bool sorted = true;
            for (size_t i = 1; i < drawLog.size(); ++i) {
                sorted = sorted && gui.GetItem<MockWidget>(drawLog[i - 1])->GetPriority()
                                >= gui.GetItem<MockWidget>(drawLog[i])->GetPriority();
            }
            CHECK(sorted);
            CHECK(gui.GetItemsIDs() == expected);
            CHECK_EQ(MockWidget::alive - before, int(expected.size()));
        }
        CHECK_EQ(fired, armed);
        CHECK_EQ(gui.GetTotalItemCount("MockWidget"), added);
    }
    CHECK_EQ(MockWidget::alive, before);
}
