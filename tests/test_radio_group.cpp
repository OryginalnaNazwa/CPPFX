#include "harness.hpp"

#include <CPPFX/CPPFX.hpp>

#include <stdexcept>
#include <string>
#include <vector>

/**********************************************************************
 *  Tests for CPPFX::RadioGroup: which button is pressed, and what
 *  happens to it when buttons get removed or renamed.
 *
 *  Headless. Buttons are found by moving the cursor over the group until
 *  the right one reports being hovered, so the tests don't depend on how
 *  they are laid out.
 **********************************************************************/

namespace fx = CPPFX;
using Labels = std::vector<std::string>;

namespace {

void Fill(fx::RadioGroup& group, const Labels& labels) {
    for (const auto& label : labels) group.AddButton(label);
}

/// Labels of every pressed button, "a b". There should only ever be one.
std::string Pressed(const fx::RadioGroup& group, const Labels& labels) {
    std::string out;
    for (const auto& label : labels) {
        if (group.IsButtonPressed(label)) out += (out.empty() ? "" : " ") + label;
    }
    return out;
}

/// Somewhere over the button, or {-1, -1} if it can't be found.
Vector2 Find(fx::RadioGroup& group, const std::string& label) {
    group.DoPassiveAction(0.0f); // arranges
    for (float y = 0.0f; y < 1000.0f; y += 5.0f) {
        for (float x = 0.0f; x < 1000.0f; x += 5.0f) {
            group.DoHoverAction(0.0f, {x, y});
            if (group.GetHoveredButton() == label) {
                group.Dehover();
                return {x, y};
            }
        }
    }
    group.Dehover();
    return {-1.0f, -1.0f};
}

void Frames(fx::GUI& gui, int count = 1) {
    Camera2D camera{};
    camera.zoom = 1.0f;
    for (int i = 0; i < count; ++i) gui.DoUI(camera);
}

}

// --- pressing ---------------------------------------------------------------

TEST(radio_first_button_starts_pressed) {
    fx::RadioGroup group;
    Fill(group, {"a", "b", "c"});
    CHECK_EQ(Pressed(group, {"a", "b", "c"}), "a");
    CHECK_EQ(group.WhichButtonIsCurrentlyPressed(), "a");
}

TEST(radio_pressing_one_unpresses_the_rest) {
    fx::RadioGroup group;
    Fill(group, {"a", "b", "c"});
    for (const char* label : {"c", "b", "b", "a"}) {
        group.PressButton(label);
        CHECK_EQ(Pressed(group, {"a", "b", "c"}), label);
    }
    CHECK_THROWS_AS(group.PressButton("nope"), std::out_of_range);
    CHECK_EQ(Pressed(group, {"a", "b", "c"}), "a");
}

TEST(radio_click_presses_the_button_under_the_cursor) {
    fx::RadioGroup group;
    Fill(group, {"a", "b", "c"});
    int changed = 0;
    group.onChange.Set([&] { ++changed; });
    group.DoFocusAction(0.0f, Find(group, "b"));
    group.DoCallbacks();
    CHECK_EQ(Pressed(group, {"a", "b", "c"}), "b");
    CHECK_EQ(changed, 1);
    group.DoFocusAction(0.0f, Find(group, "b")); // already pressed
    group.DoCallbacks();
    CHECK_EQ(changed, 1);
}

// --- removing ---------------------------------------------------------------

TEST(radio_removing_any_button_leaves_exactly_one_pressed) {
    const Labels all = {"a", "b", "c", "d"};
    for (const auto& pressed : all) {
        for (const auto& removed : all) {
            fx::RadioGroup group;
            Fill(group, all);
            group.PressButton(pressed);
            group.RemoveButton(removed);

            Labels left;
            for (const auto& label : all) if (label != removed) left.push_back(label);
            // the selection stays if it can, and goes to the first button if not
            const std::string expected = pressed != removed ? pressed : left.front();
            CHECK_EQ(pressed + "-" + removed + ": " + Pressed(group, left),
                     pressed + "-" + removed + ": " + expected);
            CHECK(!group.IsLabelTaken(removed));
        }
    }
}

TEST(radio_removing_the_pressed_button_until_none_are_left) {
    fx::RadioGroup group;
    Fill(group, {"a", "b", "c"});
    for (const char* label : {"a", "b", "c"}) {
        CHECK_EQ(group.WhichButtonIsCurrentlyPressed(), label);
        group.RemoveButton(label);
    }
    CHECK_THROWS_AS(group.WhichButtonIsCurrentlyPressed(), std::runtime_error);
    CHECK_THROWS_AS(group.RemoveButton("a"), std::runtime_error);
    group.AddButton("d"); // first one again
    CHECK_EQ(group.WhichButtonIsCurrentlyPressed(), "d");
}

TEST(radio_failed_removal_changes_nothing) {
    fx::RadioGroup group;
    Fill(group, {"a", "b"});
    group.PressButton("b");
    CHECK_THROWS_AS(group.RemoveButton("nope"), std::out_of_range);
    CHECK_THROWS_AS(group.RemoveButton(""), std::out_of_range);
    CHECK_EQ(Pressed(group, {"a", "b"}), "b");
}

/// The group keeps its buttons in two places. One left behind in either of
/// them gets hovered, arranged and asked for callbacks after being freed.
TEST(radio_removed_button_is_gone_everywhere) {
    for (const char* label : {"a", "b", "c"}) {
        fx::RadioGroup group;
        Fill(group, {"a", "b", "c"});
        group.DoHoverAction(0.0f, Find(group, label));
        group.RemoveButton(label);
        CHECK_EQ(group.GetHoveredButton(), "");
        CHECK(Find(group, label).x < 0.0f);
        group.DoCallbacks(); // the others have been hovered on the way
        CHECK(!group.HasArmedCallbacks());
        group.AddButton(label); // the label is free again
        CHECK(Find(group, label).x >= 0.0f);
    }
}

TEST(radio_callback_can_remove_buttons_through_the_gui) {
    fx::GUI gui;
    auto* group = gui.AddRadioGroup("group");
    group->MakeInvisible(); // drawing needs a window
    Fill(*group, {"a", "b", "c"});
    Frames(gui);
    group->onChange.Set([&] { group->RemoveButton(group->WhichButtonIsCurrentlyPressed()); });
    group->DoFocusAction(0.0f, Find(*group, "b"));
    Frames(gui, 2);
    CHECK(!group->IsLabelTaken("b"));
    CHECK_EQ(Pressed(*group, {"a", "c"}), "a");
}

// --- labels -----------------------------------------------------------------

TEST(radio_rejects_bad_labels) {
    fx::RadioGroup group;
    Fill(group, {"a", "b"});
    CHECK_THROWS_AS(group.AddButton(""), std::invalid_argument);
    CHECK_THROWS_AS(group.AddButton("a"), std::invalid_argument);
    CHECK_THROWS_AS(group.ChangeButtonLabel("a", "b"), std::invalid_argument);
    CHECK_THROWS_AS(group.ChangeButtonLabel("a", ""), std::invalid_argument);
    CHECK_THROWS_AS(group.ChangeButtonLabel("nope", "c"), std::out_of_range);
    CHECK_EQ(Pressed(group, {"a", "b"}), "a");
}

TEST(radio_hovered_button_is_reported_by_label) {
    fx::RadioGroup group;
    CHECK_THROWS_AS(group.GetHoveredButton(), std::runtime_error);
    Fill(group, {"a", "b"});
    CHECK_EQ(group.GetHoveredButton(), "");
    for (const char* label : {"a", "b"}) {
        group.DoHoverAction(0.0f, Find(group, label));
        CHECK_EQ(group.GetHoveredButton(), label);
    }
    group.Dehover();
    CHECK_EQ(group.GetHoveredButton(), "");
}

TEST(radio_renamed_button_answers_to_the_new_label_only) {
    fx::RadioGroup group;
    Fill(group, {"a", "b"});
    group.PressButton("b");
    group.ChangeButtonLabel("b", "new");
    CHECK(!group.IsLabelTaken("b"));
    CHECK_EQ(group.WhichButtonIsCurrentlyPressed(), "new");
    group.DoHoverAction(0.0f, Find(group, "new"));
    CHECK_EQ(group.GetHoveredButton(), "new");
    CHECK_THROWS_AS(group.RemoveButton("b"), std::out_of_range);
    group.RemoveButton("new");
    CHECK_EQ(Pressed(group, {"a"}), "a");
    CHECK(Find(group, "new").x < 0.0f);
}
