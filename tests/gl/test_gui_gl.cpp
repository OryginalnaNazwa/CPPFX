#include "harness.hpp"
#include "mock_widgets.hpp"

#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

/**********************************************************************
 *  Interaction and drawing tests for CPPFX::GUI.
 *
 *  Opens a window, moves the real cursor over it and presses the button
 *  with raylib's automation events, so everything goes through DoUI just
 *  like it would in an app. Don't touch the mouse while these run.
 *
 *  Mocks are 200 x 100 unless a test says otherwise.
 **********************************************************************/

using namespace mocks;
using fx::GUI;

namespace {

bool DisplayAvailable() {
    if (std::getenv("CPPFX_TESTS_NO_WINDOW") != nullptr) return false;
#if defined(__linux__)
    return std::getenv("DISPLAY") != nullptr ||
           std::getenv("WAYLAND_DISPLAY") != nullptr;
#else
    return true;
#endif
}

// raylib keeps its AutomationEventType in rcore.c, so these are copied from
// there (6.0). Session checks that they still do what they should.
constexpr unsigned KEY_UP_EVENT = 1, KEY_DOWN_EVENT = 2, BUTTON_UP_EVENT = 5, BUTTON_DOWN_EVENT = 6;

void Play(unsigned type, int param) {
    AutomationEvent event{};
    event.type = type;
    event.params[0] = param;
    PlayAutomationEvent(event);
}

struct WindowFixture {
    WindowFixture() {
        SetTraceLogLevel(LOG_NONE);
        InitWindow(400, 400, "CPPFX tests");
    }
    ~WindowFixture() {
        if (IsWindowReady()) CloseWindow();
    }
};

/// A window, a GUI and a mouse.
struct Session {
    WindowFixture window; // first, so the GUI goes before it
    GUI gui;
    Camera2D camera{};
    bool ready = false;

    Session() {
        camera.zoom = 1.0f;
        if (!IsWindowReady()) return;
        for (int i = 0; i < 100 && !IsCursorOnScreen(); ++i) EmptyFrame(390, 390);
        Play(BUTTON_DOWN_EVENT, MOUSE_BUTTON_LEFT);
        const bool pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        Play(BUTTON_UP_EVENT, MOUSE_BUTTON_LEFT);
        EmptyFrame(390, 390);
        ready = IsCursorOnScreen() && pressed && !IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    }

    static void EmptyFrame(int x, int y) {
        SetMousePosition(x, y);
        BeginDrawing();
        EndDrawing();
    }

    /// One frame with the cursor at x, y.
    void Hover(int x, int y) { Frame(x, y, {&gui}); }
    /// One frame in which the button goes down at x, y. Released before the next.
    void Click(int x, int y) {
        Play(BUTTON_DOWN_EVENT, MOUSE_BUTTON_LEFT);
        Frame(x, y, {&gui});
    }
    /// One frame with the button held since the last one.
    void Hold(int x, int y) {
        Play(BUTTON_DOWN_EVENT, MOUSE_BUTTON_LEFT);
        PollInputEvents(); // no longer "just pressed"
        Frame(x, y, {&gui});
    }
    void Frame(int x, int y, const std::vector<GUI*>& guis) {
        SetMousePosition(x, y);
        BeginDrawing();
        ClearBackground(BLACK);
        BeginMode2D(camera);
        for (GUI* g : guis) g->DoUI(camera);
        EndMode2D();
        Play(BUTTON_UP_EVENT, MOUSE_BUTTON_LEFT);
        EndDrawing();
    }
    /// Takes the cursor out of the window. Returns false if it won't leave.
    static bool LeaveWindow() {
        for (int i = 0; i < 100 && IsCursorOnScreen(); ++i) EmptyFrame(-30, -30);
        return !IsCursorOnScreen();
    }

    MockWidget* AddMock(const std::string& id, float x, float y, float w = 200.0f, float h = 100.0f) {
        auto* item = gui.AddItem<MockWidget>(id);
        item->SetXY(x, y);
        item->SetDimensions(w, h);
        return item;
    }
};

#define OPEN_SESSION(s)                                                        \
    if (!DisplayAvailable()) SKIP("no display");                               \
    Session s;                                                                 \
    if (!IsWindowReady()) SKIP("window could not be created");                 \
    if (!s.ready) SKIP("the cursor can't be controlled here")

/// Counts onClick, onFocus, onHover and onDehover of one item.
struct Counter {
    int click = 0, focus = 0, hover = 0, dehover = 0;
    explicit Counter(fx::Item* item) {
        item->onClick.Set([this] { ++click; });
        item->onFocus.Set([this] { ++focus; });
        item->onHover.Set([this] { ++hover; });
        item->onDehover.Set([this] { ++dehover; });
    }
    Counter(const Counter&) = delete;
};

/// Draws a solid 20 x 20 square, to see where it ends up.
class Pixel : public fx::Item {
public:
    Pixel() : Item("Pixel", 20.0f, 20.0f) {}
    void DrawMyself(float) const override {
        DrawRectangleRec(::Rectangle{xAnchor, yAnchor, width, height}, colour.GetColour());
    }
    void DoFocusAction(float) override {}
    static std::string GetClassID() { return "Pixel"; }
};

std::string Rgb(Color c) {
    return std::to_string(c.r) + "," + std::to_string(c.g) + "," + std::to_string(c.b);
}

/// Draws into a texture and reads it back.
template <typename F>
std::vector<std::string> Sample(const std::vector<Vector2>& points, F draw) {
    RenderTexture2D target = LoadRenderTexture(400, 400);
    BeginTextureMode(target);
    ClearBackground(BLACK);
    draw();
    EndTextureMode();
    Image image = LoadImageFromTexture(target.texture);
    ImageFlipVertical(&image);
    std::vector<std::string> out;
    for (Vector2 p : points) out.push_back(Rgb(GetImageColor(image, int(p.x), int(p.y))));
    UnloadImage(image);
    UnloadRenderTexture(target);
    return out;
}

}

// --- clicks -----------------------------------------------------------------

TEST(gui_gl_click_fires_and_focuses) {
    OPEN_SESSION(s);
    auto* a = s.AddMock("a", 10, 10);
    Counter count(a);
    s.Click(50, 50);
    CHECK_EQ(count.click, 1);
    CHECK_EQ(count.focus, 1);
    CHECK(a->IsFocused());
    CHECK_EQ(a->clickFocusActions, 1); // the frame of the click gets the mouse
    CHECK_EQ(a->focusActions, 0);
    CHECK_NEAR(a->lastClickAt.x, 50.0, 0.001);
    CHECK_NEAR(a->lastClickAt.y, 50.0, 0.001);
    s.Hover(50, 50);
    CHECK_EQ(count.click, 1);
    CHECK_EQ(a->clickFocusActions, 1);
    CHECK_EQ(a->focusActions, 1); // the following ones don't
}

TEST(gui_gl_clicking_a_focused_item_again) {
    OPEN_SESSION(s);
    auto* a = s.AddMock("a", 10, 10);
    Counter count(a);
    s.Click(50, 50);
    s.Click(60, 60);
    s.Click(70, 70);
    CHECK_EQ(count.click, 3);
    CHECK_EQ(count.focus, 1);
    CHECK_NEAR(a->lastClickAt.x, 70.0, 0.001);
}

TEST(gui_gl_holding_the_button_is_not_clicking) {
    OPEN_SESSION(s);
    auto* a = s.AddMock("a", 10, 10);
    Counter count(a);
    s.Hold(50, 50);
    s.Hold(50, 50);
    CHECK_EQ(count.click, 0);
    CHECK(!a->IsFocused());
}

TEST(gui_gl_clicking_elsewhere_defocuses) {
    OPEN_SESSION(s);
    auto* a = s.AddMock("a", 0, 0, 100, 100);
    auto* b = s.AddMock("b", 200, 200, 100, 100);
    Counter countA(a), countB(b);
    s.Click(50, 50);
    s.Click(250, 250);
    CHECK(!a->IsFocused());
    CHECK(b->IsFocused());
    s.Click(150, 150); // nothing there
    CHECK(!b->IsFocused());
    CHECK_EQ(countA.click, 1);
    CHECK_EQ(countB.click, 1);
    s.Click(50, 50);
    CHECK_EQ(countA.focus, 2); // gained focus again
}

TEST(gui_gl_edges_belong_to_the_item) {
    OPEN_SESSION(s);
    Counter count(s.AddMock("a", 100, 100, 50, 50));
    s.Click(100, 100);
    s.Click(150, 150);
    CHECK_EQ(count.click, 2);
    s.Click(99, 120);
    s.Click(151, 120);
    s.Click(120, 99);
    s.Click(120, 151);
    CHECK_EQ(count.click, 2);
}

TEST(gui_gl_topmost_item_gets_the_click) {
    OPEN_SESSION(s);
    auto* under = s.AddMock("under", 0, 0);
    auto* over = s.AddMock("over", 0, 0); // same priority, added later = drawn later
    Counter countUnder(under), countOver(over);
    s.Click(50, 50);
    CHECK_EQ(countOver.click, 1);
    CHECK_EQ(countUnder.click, 0);
    s.gui.SetAboveHighestPriority("under");
    s.Click(50, 50);
    CHECK_EQ(countOver.click, 1);
    CHECK_EQ(countUnder.click, 1);
    CHECK(!over->IsFocused());
}

TEST(gui_gl_clicks_pass_through_until_eaten) {
    OPEN_SESSION(s);
    auto* bottom = s.AddMock("bottom", 0, 0);
    auto* middle = s.AddMock("middle", 0, 0);
    auto* top = s.AddMock("top", 0, 0);
    Counter countBottom(bottom), countMiddle(middle), countTop(top);
    top->LetClicksThrough();
    s.Click(50, 50);
    CHECK_EQ(countTop.click, 1);
    CHECK_EQ(countMiddle.click, 1);
    CHECK_EQ(countBottom.click, 0);
    CHECK(top->IsFocused());
    CHECK(middle->IsFocused());
    middle->LetClicksThrough();
    s.Click(50, 50);
    CHECK_EQ(countBottom.click, 1);
    top->ConsumeClicks();
    s.Click(50, 50);
    CHECK_EQ(countTop.click, 3);
    CHECK_EQ(countMiddle.click, 2);
    CHECK(!middle->IsFocused());
    CHECK(!bottom->IsFocused());
}

TEST(gui_gl_inactive_items_are_not_in_the_way) {
    OPEN_SESSION(s);
    auto* under = s.AddMock("under", 0, 0);
    auto* over = s.AddMock("over", 0, 0);
    Counter countUnder(under), countOver(over);
    over->MakeInactive();
    s.Click(50, 50);
    CHECK_EQ(countOver.click, 0);
    CHECK_EQ(countUnder.click, 1);
    over->MakeActive();
    over->MakeInvisible(); // can't be seen, can be clicked
    s.Click(50, 50);
    CHECK_EQ(countOver.click, 1);
    CHECK_EQ(countUnder.click, 1);
}

TEST(gui_gl_item_deactivated_while_focused_stops_acting) {
    OPEN_SESSION(s);
    auto* a = s.AddMock("a", 0, 0);
    s.Click(50, 50);
    a->MakeInactive();
    s.Hover(50, 50);
    CHECK_EQ(a->focusActions, 0);
    s.Click(300, 300); // and can still lose focus
    CHECK(!a->IsFocused());
}

// --- hover ------------------------------------------------------------------

TEST(gui_gl_hover_fires_once_on_each_side) {
    OPEN_SESSION(s);
    auto* a = s.AddMock("a", 0, 0, 100, 100);
    Counter count(a);
    for (int i = 0; i < 3; ++i) s.Hover(50, 50 + i);
    CHECK_EQ(count.hover, 1);
    CHECK_EQ(count.dehover, 0);
    CHECK(a->IsHovered());
    CHECK_EQ(a->hoverActions, 3); // the action is every frame, the callback isn't
    CHECK_NEAR(a->lastHoverAt.y, 52.0, 0.001);
    for (int i = 0; i < 3; ++i) s.Hover(300, 300);
    CHECK_EQ(count.hover, 1);
    CHECK_EQ(count.dehover, 1);
    CHECK(!a->IsHovered());
    CHECK_EQ(a->hoverActions, 3);
    s.Hover(50, 50);
    CHECK_EQ(count.hover, 2);
    CHECK_EQ(count.click, 0);
}

TEST(gui_gl_hover_and_click_work_on_the_first_frame) {
    OPEN_SESSION(s);
    auto* a = s.AddMock("a", 0, 0, 100, 100);
    Counter count(a);
    int moved = 0;
    a->onMove.Set([&] { ++moved; });
    a->SetX(1.0f);
    s.Click(50, 50);
    CHECK_EQ(count.hover, 1);
    CHECK_EQ(count.click, 1);
    CHECK_EQ(count.focus, 1);
    CHECK_EQ(moved, 0); // unlike what setting it up has armed
    s.Hover(300, 300);
    CHECK_EQ(count.dehover, 1);
}

TEST(gui_gl_hover_moves_between_items_in_one_frame) {
    OPEN_SESSION(s);
    Counter countA(s.AddMock("a", 0, 0, 100, 100));
    Counter countB(s.AddMock("b", 200, 0, 100, 100));
    s.Hover(50, 50);
    s.Hover(250, 50);
    CHECK_EQ(countA.dehover, 1);
    CHECK_EQ(countB.hover, 1);
}

TEST(gui_gl_covered_items_are_not_hovered) {
    OPEN_SESSION(s);
    auto* under = s.AddMock("under", 0, 0);
    auto* over = s.AddMock("over", 0, 0);
    s.Hover(50, 50);
    CHECK(over->IsHovered());
    CHECK(!under->IsHovered());
    over->LetClicksThrough();
    s.Hover(50, 50);
    CHECK(over->IsHovered());
    CHECK(under->IsHovered());
    over->ConsumeClicks();
    s.Hover(50, 50);
    CHECK(!under->IsHovered());
}

TEST(gui_gl_leaving_the_window_dehovers) {
    OPEN_SESSION(s);
    auto* a = s.AddMock("a", 0, 0);
    Counter count(a);
    s.Hover(0, 50);
    CHECK_EQ(count.hover, 1);
    if (!Session::LeaveWindow()) SKIP("the cursor won't leave the window");
    BeginDrawing();
    s.gui.DoUI(s.camera);
    EndDrawing();
    CHECK_EQ(count.dehover, 1);
    CHECK(!a->IsHovered());
}

TEST(gui_gl_item_leaving_the_cursor_dehovers) {
    OPEN_SESSION(s);
    auto* a = s.AddMock("a", 0, 0, 100, 100);
    Counter count(a);
    s.Hover(50, 50);
    a->SetX(200.0f);
    s.Hover(50, 50);
    CHECK_EQ(count.dehover, 1);
    a->SetX(0.0f);
    s.Hover(50, 50);
    CHECK_EQ(count.hover, 2);
    a->MakeInactive();
    s.Hover(50, 50);
    CHECK_EQ(count.dehover, 2);
}

TEST(gui_gl_removing_a_hovered_item) {
    OPEN_SESSION(s);
    const int before = MockWidget::alive;
    Counter count(s.AddMock("a", 0, 0));
    auto* under = s.AddMock("b", 0, 0);
    s.gui.SetAboveHighestPriority("a");
    s.Hover(50, 50);
    CHECK_EQ(count.hover, 1);
    s.gui.RemoveItem("a");
    s.Hover(50, 50);
    CHECK_EQ(count.dehover, 0); // gone, nobody to tell
    CHECK(under->IsHovered());  // what was below takes over
    s.gui.Close();
    CHECK_EQ(MockWidget::alive, before);
    s.Hover(50, 50);
}

TEST(gui_gl_swap_hover_colour) {
    OPEN_SESSION(s);
    auto* a = s.AddMock("a", 0, 0, 100, 100);
    a->colour.SetColour(RED);
    a->hoveredColour.SetColour(BLUE);
    a->SetHoverCallbacksToSwap();
    s.Hover(50, 50);
    CHECK_EQ(Rgb(a->colour.GetColour()), Rgb(BLUE));
    s.Hover(50, 50);
    CHECK_EQ(Rgb(a->colour.GetColour()), Rgb(BLUE));
    s.Hover(300, 300);
    CHECK_EQ(Rgb(a->colour.GetColour()), Rgb(RED));
}

TEST(gui_gl_swap_hover_colour_set_while_hovered) {
    OPEN_SESSION(s);
    auto* a = s.AddMock("a", 0, 0, 100, 100);
    a->colour.SetColour(RED);
    a->hoveredColour.SetColour(BLUE);
    s.Hover(50, 50);
    a->SetHoverCallbacksToSwap();
    CHECK_EQ(Rgb(a->colour.GetColour()), Rgb(BLUE));
    s.Hover(300, 300);
    CHECK_EQ(Rgb(a->colour.GetColour()), Rgb(RED));
}

// --- coordinates ------------------------------------------------------------

TEST(gui_gl_camera_moves_world_items_only) {
    OPEN_SESSION(s);
    auto* world = s.AddMock("world", 1000, 1000, 50, 50);
    auto* screen = s.AddMock("screen", 10, 10, 50, 50);
    screen->SetToScreen();
    Counter countWorld(world), countScreen(screen);
    s.camera.target = {950.0f, 950.0f};
    s.camera.zoom = 2.0f;
    s.Click(120, 120); // world 1010, 1010
    CHECK_EQ(countWorld.click, 1);
    CHECK_NEAR(world->lastClickAt.x, 1010.0, 0.01); // the item's own coordinates
    CHECK_NEAR(world->lastHoverAt.y, 1010.0, 0.01);
    s.Click(20, 20);
    CHECK_EQ(countWorld.click, 1);
    CHECK_EQ(countScreen.click, 1);
    CHECK_NEAR(screen->lastClickAt.x, 20.0, 0.01);
    CHECK_NEAR(screen->lastHoverAt.x, 20.0, 0.01);
}

TEST(gui_gl_rotated_camera) {
    OPEN_SESSION(s);
    Counter count(s.AddMock("a", 0, 0, 100, 50));
    s.camera.offset = {200.0f, 200.0f};
    s.camera.rotation = 90.0f; // x points down, y points left
    s.Click(175, 280);
    CHECK_EQ(count.click, 1);
    s.Click(280, 225); // where it'd be without the rotation
    CHECK_EQ(count.click, 1);
}

TEST(gui_gl_global_screen_base_overrides_items) {
    OPEN_SESSION(s);
    auto* a = s.AddMock("a", 10, 10, 50, 50);
    Counter count(a);
    s.camera.target = {5000.0f, 5000.0f};
    s.Click(20, 20);
    CHECK_EQ(count.click, 0);
    s.gui.SetGlobalScreenBased();
    s.Click(20, 20);
    CHECK_EQ(count.click, 1);
    CHECK_NEAR(a->lastClickAt.x, 20.0, 0.01);
    s.gui.SetGlobalWorldBased();
    s.Click(20, 20);
    CHECK_EQ(count.click, 1);
}

TEST(gui_gl_draws_screen_and_world_items_in_place) {
    OPEN_SESSION(s);
    // world, screen, world: the camera has to go off and on again
    const struct { const char* id; float x; Color colour; bool screen; } items[] = {
        {"w1", 10.0f, RED, false}, {"s", 10.0f, GREEN, true}, {"w2", 60.0f, BLUE, false}};
    for (const auto& i : items) {
        auto* item = s.gui.AddItem<Pixel>(i.id);
        item->SetXY(i.x, 10.0f);
        item->colour.SetColour(i.colour);
        if (i.screen) item->SetToScreen();
    }
    s.camera.offset = {100.0f, 0.0f};
    const std::vector<Vector2> points = {{20, 20}, {120, 20}, {170, 20}, {220, 20}, {70, 20}};
    const auto draw = [&] {
        BeginMode2D(s.camera);
        s.gui.DoUI(s.camera);
        DrawRectangle(110, 10, 20, 20, WHITE); // the user's own drawing, after DoUI
        EndMode2D();
    };
    auto seen = Sample(points, draw);
    CHECK_EQ(seen[0], Rgb(GREEN));
    CHECK_EQ(seen[1], Rgb(RED));
    CHECK_EQ(seen[2], Rgb(BLUE));
    CHECK_EQ(seen[3], Rgb(WHITE)); // the camera is still on
    CHECK_EQ(seen[4], Rgb(BLACK));

    s.gui.RemoveItem("w2"); // now the last one drawn is screen based
    seen = Sample(points, draw);
    CHECK_EQ(seen[0], Rgb(GREEN));
    CHECK_EQ(seen[3], Rgb(WHITE));

    s.gui.SetGlobalScreenBased();
    s.gui.SetAboveHighestPriority("w1");
    seen = Sample(points, draw);
    CHECK_EQ(seen[0], Rgb(RED)); // covers the green one
    CHECK_EQ(seen[1], Rgb(BLACK));
    CHECK_EQ(seen[3], Rgb(WHITE));
}

TEST(gui_gl_draws_higher_priority_on_top) {
    OPEN_SESSION(s);
    for (auto [id, colour] : {std::pair{"red", RED}, std::pair{"blue", BLUE}}) {
        s.gui.AddItem<Pixel>(id)->colour.SetColour(colour);
    }
    const auto shown = [&]() -> std::string {
        return Sample({{10, 10}}, [&] {
            BeginMode2D(s.camera);
            s.gui.DoUI(s.camera);
            EndMode2D();
        }).at(0);
    };
    CHECK_EQ(shown(), Rgb(BLUE));
    s.gui.SetAboveHighestPriority("red");
    CHECK_EQ(shown(), Rgb(RED));
    s.gui.GetItem<Pixel>("red")->MakeInvisible();
    CHECK_EQ(shown(), Rgb(BLUE));
}

// --- callbacks started by the mouse --------------------------------------------

TEST(gui_gl_click_callback_removes_its_item) {
    OPEN_SESSION(s);
    const int before = MockWidget::alive;
    auto* a = s.AddMock("a", 0, 0);
    Counter under(s.AddMock("under", 0, 0));
    s.gui.SetAboveHighestPriority("a");
    int clicked = 0;
    a->onClick.Set([&] { ++clicked; s.gui.RemoveItem("a"); });
    s.Click(50, 50);
    CHECK_EQ(clicked, 1);
    CHECK_EQ(under.click, 0); // the click doesn't fall through
    CHECK_EQ(MockWidget::alive - before, 1);
    s.Click(50, 50);
    CHECK_EQ(clicked, 1);
    CHECK_EQ(under.click, 1);
}

TEST(gui_gl_click_callback_removes_another_hit_item) {
    OPEN_SESSION(s);
    auto* under = s.AddMock("under", 0, 0);
    auto* over = s.AddMock("over", 0, 0);
    over->LetClicksThrough();
    int fired = 0;
    // both are hit, and whichever goes first takes the other one out
    over->onClick.Set([&] { ++fired; s.gui.RemoveItem("under"); });
    under->onClick.Set([&] { ++fired; s.gui.RemoveItem("over"); });
    s.Click(50, 50);
    CHECK_EQ(fired, 1);
    CHECK_EQ(s.gui.GetItemsIDs().size(), 1u);
    s.Hover(50, 50);
}

TEST(gui_gl_item_added_under_the_cursor_is_not_clicked) {
    OPEN_SESSION(s);
    auto* opener = s.AddMock("opener", 0, 0);
    int clicked = 0;
    opener->onClick.Set([&] {
        if (s.gui.HasItem("popup")) return;
        auto* popup = s.AddMock("popup", 0, 0);
        popup->onClick.Set([&] { ++clicked; });
        s.gui.SetAboveHighestPriority("popup");
    });
    s.Click(50, 50);
    s.Hover(50, 50);
    CHECK_EQ(clicked, 0);
    CHECK(s.gui.GetItem<MockWidget>("popup")->IsHovered());
    s.Click(50, 50);
    CHECK_EQ(clicked, 1);
}

TEST(gui_gl_change_made_by_on_click_fires_the_same_frame) {
    OPEN_SESSION(s);
    auto* a = s.AddMock("a", 0, 0, 100, 100);
    std::string log;
    a->onClick.Set([&] { log += "click "; a->SetX(5.0f); });
    a->onMove.Set([&] { log += "move "; });
    a->DisarmCallbacks();
    s.Click(50, 50);
    CHECK_EQ(log, "click move "); // onClick goes first, so what it changes doesn't wait a frame
}

TEST(gui_gl_spinner_change_fires_with_the_click) {
    OPEN_SESSION(s);
    auto* spinner = s.gui.AddSpinner("spinner");
    spinner->SetXY(50.0f, 50.0f);
    int changed = 0;
    spinner->onChange.Set([&] { ++changed; });
    const float start = spinner->GetValue();
    const int x = int(spinner->GetX() + spinner->GetWidth()) - 5;
    s.Click(x, int(spinner->GetY()) + 5);
    CHECK_EQ(changed, 1);
    CHECK(spinner->GetValue() != start);
    s.Click(x, int(spinner->GetY() + spinner->GetHeight()) - 5);
    CHECK_EQ(changed, 2);
    CHECK_NEAR(spinner->GetValue(), start, 0.001);
}

TEST(gui_gl_text_field_submits_through_the_gui) {
    OPEN_SESSION(s);
    auto* field = s.gui.AddTextField("field");
    field->SetXY(50.0f, 50.0f);
    int submitted = 0;
    field->onSubmit.Set([&] { ++submitted; });
    Play(KEY_DOWN_EVENT, KEY_ENTER);
    s.Hover(100, 100); // not focused, so it's not for this field
    Play(KEY_UP_EVENT, KEY_ENTER);
    s.Click(100, 100);
    CHECK_EQ(submitted, 0);
    CHECK(field->IsFocused());
    Play(KEY_DOWN_EVENT, KEY_ENTER);
    s.Hover(100, 100);
    Play(KEY_UP_EVENT, KEY_ENTER);
    CHECK_EQ(submitted, 1);
    CHECK(!field->IsFocused());
}

TEST(gui_gl_checkbox_toggles_per_click) {
    OPEN_SESSION(s);
    auto* box = s.gui.AddCheckBox("box");
    box->SetXY(50.0f, 50.0f);
    const bool start = box->IsPressed();
    s.Click(60, 60);
    CHECK(box->IsPressed() != start);
    s.Hover(60, 60);
    s.Hover(60, 60);
    CHECK(box->IsPressed() != start);
    s.Click(60, 60);
    CHECK_EQ(box->IsPressed(), start);
}

TEST(gui_gl_second_click_closes_a_dropdown) {
    OPEN_SESSION(s);
    auto* dropdown = s.gui.AddDropDown<int>("dropdown");
    dropdown->SetXY(50.0f, 50.0f);
    dropdown->AddItem("one", 1);
    s.Click(100, 60);
    CHECK(dropdown->IsFocused());
    s.Click(100, 60); // focusing it again would open it again
    CHECK(!dropdown->IsFocused());
}

// --- custom widgets -------------------------------------------------------------

TEST(gui_gl_custom_container_lets_clicks_reach_children) {
    OPEN_SESSION(s);
    auto* a = s.AddMock("a", 0, 0, 5, 5);
    auto* b = s.AddMock("b", 0, 0, 50, 50);
    auto* box = s.gui.AddItem<MockContainer>("box");
    box->AddItem(a);
    box->AddItem(b);
    box->SetXY(100.0f, 100.0f);
    Counter countB(b), countBox(box);
    s.Hover(0, 0); // arranges
    s.Click(130, 130);
    CHECK_EQ(countB.click, 1);
    CHECK_EQ(countBox.click, 0);
    s.Click(300, 300); // only the container
    CHECK_EQ(countBox.click, 1);
    CHECK(!box->IsFocused()); // containers let go right away
}

TEST(gui_gl_custom_button_behaves_like_a_button) {
    OPEN_SESSION(s);
    auto* button = s.gui.AddItem<FancyButton>("button");
    Counter count(button);
    s.Click(50, 50);
    CHECK_EQ(count.click, 1);
    CHECK(button->IsFocused());
    for (int i = 0; i < 100 && button->IsFocused(); ++i) {
        WaitTime(0.005);
        s.Hover(50, 50);
    }
    CHECK(!button->IsFocused()); // pops back up on its own
    CHECK_EQ(count.click, 1);
}

// --- more than one GUI ------------------------------------------------------------

TEST(gui_gl_two_guis_share_a_window) {
    OPEN_SESSION(s);
    GUI other;
    Counter one(s.AddMock("a", 0, 0, 100, 100));
    auto* b = other.AddItem<MockWidget>("a");
    b->SetXY(200.0f, 0.0f);
    Counter two(b);
    for (const int x : {50, 250, 250}) {
        Play(BUTTON_DOWN_EVENT, MOUSE_BUTTON_LEFT);
        s.Frame(x, 50, {&s.gui, &other});
    }
    CHECK_EQ(one.click, 1);
    CHECK_EQ(two.click, 2);
    CHECK_EQ(one.dehover, 1);
}

TEST(gui_gl_elapsed_time_grows_and_close_resets_it) {
    OPEN_SESSION(s);
    auto* a = s.AddMock("a", 0, 0);
    float last = 0.0f;
    bool grows = true;
    for (int i = 0; i < 5; ++i) {
        WaitTime(0.01);
        s.Hover(0, 0);
        s.Hover(0, 0);
        grows = grows && a->lastElapsed > last;
        last = a->lastElapsed;
    }
    CHECK(grows);
    s.gui.Close();
    a = s.AddMock("a", 0, 0);
    s.Hover(0, 0);
    CHECK(a->lastElapsed < last);
}

// --- every built-in -----------------------------------------------------------------

/// Puts a widget through a whole life: drawn, hovered, clicked, left, removed.
template <typename T>
void Exercise(Session& s, const char* name) {
    auto* item = s.gui.AddItem<T>("item");
    item->SetXY(100.0f, 100.0f);
    Counter count(item);
    const int x = 100 + int(item->GetWidth() / 2.0f), y = 100 + int(item->GetHeight() / 2.0f);
    s.Hover(5, 5);
    s.Hover(x, y);
    s.Click(x, y);
    s.Hover(x, y);
    s.Click(5, 5);
    s.Hover(5, 5);
    const std::string got = std::string(name) + " " + std::to_string(count.hover) + std::to_string(count.click)
                          + std::to_string(count.focus) + std::to_string(count.dehover);
    CHECK_EQ(got, std::string(name) + " 1111");
    CHECK(!item->IsFocused());
    s.Click(x, y);
    s.gui.RemoveItem(item); // focused, hovered and all
    s.Hover(x, y);
    CHECK(!s.gui.HasItem("item"));
}

TEST(gui_gl_every_builtin_survives_a_click) {
    OPEN_SESSION(s);
    Exercise<fx::TextField>(s, "TextField");
    Exercise<fx::PasswordField>(s, "PasswordField");
    Exercise<fx::NumericField>(s, "NumericField");
    Exercise<fx::Label>(s, "Label");
    Exercise<fx::Button>(s, "Button");
    Exercise<fx::PressedButton>(s, "PressedButton");
    Exercise<fx::CheckBox>(s, "CheckBox");
    Exercise<fx::RadioButton>(s, "RadioButton");
    Exercise<fx::RadioGroup>(s, "RadioGroup");
    Exercise<fx::VBox>(s, "VBox");
    Exercise<fx::HBox>(s, "HBox");
    Exercise<fx::Workspace>(s, "Workspace");
    Exercise<fx::AnchorPane>(s, "AnchorPane");
    Exercise<fx::Spinner>(s, "Spinner");
    Exercise<fx::EditableSpinner>(s, "EditableSpinner");
    Exercise<fx::ProgressIndicator>(s, "ProgressIndicator");
    Exercise<fx::ProgressBar>(s, "ProgressBar");
    Exercise<fx::DropDown<int>>(s, "DropDown");
    Exercise<fx::ComboBox>(s, "ComboBox");
    Exercise<fx::SearchableDropDown>(s, "SearchableDropDown");
    Exercise<fx::List<int>>(s, "List");
    Exercise<fx::PieChart>(s, "PieChart");
    Exercise<fx::Line>(s, "Line");
    Exercise<fx::Square>(s, "Square");
    Exercise<fx::Rectangle>(s, "Rectangle");
    Exercise<fx::Circle>(s, "Circle");
    Exercise<fx::Sprite>(s, "Sprite");
}
