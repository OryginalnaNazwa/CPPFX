#ifndef CPPFX_TEST_MOCK_WIDGETS_HPP
#define CPPFX_TEST_MOCK_WIDGETS_HPP

#include <CPPFX/CPPFX.hpp>

#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

/**********************************************************************
 *  @file mock_widgets.hpp
 *  @brief Custom widgets for the GUI tests.
 *
 *  Written the way the README tells users to write theirs, using only
 *  what a user of the library has. They draw nothing, so GUI::DoUI works
 *  on them without a window.
 **********************************************************************/

namespace mocks {

namespace fx = CPPFX;

/// IDs of the mocks drawn so far, in drawing order.
inline std::vector<std::string> drawLog;

/// The plain one: counts what the GUI does to it.
class MockWidget : public fx::Item {
public:
    MockWidget() : Item("MockWidget") { ++alive; }
    ~MockWidget() override { --alive; }
    MockWidget(const MockWidget&) = delete;
    MockWidget& operator=(const MockWidget&) = delete;

    static inline int alive = 0; ///< instances that currently exist

    fx::Callback onPoke{"onPoke"}; ///< a callback Item knows nothing about
    void Poke() { onPoke.Arm(); }

    mutable int drawn = 0;
    int passive = 0;
    int focusActions = 0;      ///< without the mouse
    int clickFocusActions = 0; ///< with the mouse
    int hoverActions = 0;
    float lastElapsed = -1.0f;
    Vector2 lastHoverAt{-1.0f, -1.0f};
    Vector2 lastClickAt{-1.0f, -1.0f};
    std::function<void()> duringPassive; ///< runs inside DoPassiveAction

    void DrawMyself(float) const override {
        ++drawn;
        drawLog.push_back(ID);
    }
    void DoPassiveAction(float elapsedTime) override {
        ++passive;
        lastElapsed = elapsedTime;
        if (duringPassive) {
            auto action = duringPassive; // it may reset the member
            action();
        }
    }
    void DoHoverAction(float, const Vector2 mousePosition) override {
        ++hoverActions;
        lastHoverAt = mousePosition;
    }
    void DoFocusAction(float) override { ++focusActions; }
    void DoFocusAction(float, Vector2 mousePosition) override {
        ++clickFocusActions;
        lastClickAt = mousePosition;
    }

    static std::string GetClassID() { return "MockWidget"; }

protected:
    void GetCallbacks(std::vector<fx::Callback*>& out) override {
        Item::GetCallbacks(out);
        out.push_back(&onPoke);
    }
};

/// The least a widget can get away with.
class MinimalWidget : public fx::Item {
public:
    MinimalWidget() : Item("MinimalWidget") {}
    void DrawMyself(float) const override {}
    void DoFocusAction(float) override {}
    static std::string GetClassID() { return "MinimalWidget"; }
};

/// Lays its children out diagonally, 10 px apart.
class MockContainer : public fx::Container {
public:
    MockContainer() : Item("MockContainer", 300.0f, 300.0f), Container("MockContainer", 300.0f, 300.0f) {}

    int arranged = 0;

    void SetPositionsOfItems() override {
        ++arranged;
        float offset = 0.0f;
        for (Item* item : ItemsInDrawingOrder) {
            item->SetXY(xAnchor + offset, yAnchor + offset);
            offset += 10.0f;
        }
    }
    void DrawMyself(float) const override { drawLog.push_back(ID); }
    size_t ChildCount() const { return ItemsInDrawingOrder.size(); }

    static std::string GetClassID() { return "MockContainer"; }
};

/// Gains and loses callbacks at runtime.
class DynamicWidget : public fx::Item {
public:
    DynamicWidget() : Item("DynamicWidget") {}

    std::vector<std::unique_ptr<fx::Callback>> extras;

    fx::Callback* AddExtra() {
        extras.push_back(std::make_unique<fx::Callback>("extra"));
        callbackCacheDirty = true;
        return extras.back().get();
    }
    void RemoveLastExtra() {
        extras.pop_back();
        callbackCacheDirty = true;
    }
    void DrawMyself(float) const override {}
    void DoFocusAction(float) override {}
    static std::string GetClassID() { return "DynamicWidget"; }

protected:
    void GetCallbacks(std::vector<fx::Callback*>& out) override {
        Item::GetCallbacks(out);
        for (auto& extra : extras) out.push_back(extra.get());
    }
};

/// Built on an existing widget, under its own name.
class FancyButton : public fx::Button {
public:
    FancyButton() : Item("FancyButton"), Button() {}
    void DrawMyself(float) const override { drawLog.push_back(ID); }
    static std::string GetClassID() { return "FancyButton"; }
};

/// Same, but forgets to call Item("..."), so it has no fxID.
class NamelessButton : public fx::Button {
public:
    NamelessButton() = default;
};

template <typename T>
class TemplatedWidget : public fx::Item {
public:
    TemplatedWidget() : Item("TemplatedWidget") {}
    T value{};
    void DrawMyself(float) const override {}
    void DoFocusAction(float) override {}
    static std::string GetClassID() { return "TemplatedWidget"; }
};

/// Fails to construct.
class ExplodingWidget : public MinimalWidget {
public:
    ExplodingWidget() { throw std::logic_error("boom"); }
};

}

#endif // CPPFX_TEST_MOCK_WIDGETS_HPP
