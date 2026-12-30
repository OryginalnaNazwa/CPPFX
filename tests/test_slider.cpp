#include "harness.hpp"

#include <CPPFX/CPPFX.hpp>

#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

/**********************************************************************
 *  Tests for Slider.
 *
 *  Headless: nothing here draws, and dragging needs a held mouse button,
 *  so only clicks and hover are tested - through the real
 *  DoFocusAction(dt, mousePosition) and DoHoverAction. Default geometry: x 0, y 0, 200 x 40, handle
 *  radius 20.
 **********************************************************************/

namespace fx = CPPFX;

namespace {

constexpr float NAN_F = std::numeric_limits<float>::quiet_NaN();

/// Catches what CPPFX_WARN prints for as long as it lives.
struct CerrCapture {
    std::ostringstream out;
    std::streambuf* old;
    CerrCapture() : old(std::cerr.rdbuf(out.rdbuf())) {}
    ~CerrCapture() { std::cerr.rdbuf(old); }
    bool Contains(const std::string& s) const { return out.str().find(s) != std::string::npos; }
    bool Empty() const { return out.str().empty(); }
};

/// Callbacks only arm once something is set, so give them a no-op.
void Watch(fx::Callback& cb) { cb.Set([] {}); }

void Click(fx::Slider& s, float x, float y = 20.0f) { s.DoFocusAction(0.0f, {x, y}); }

} // namespace

// --- Defaults --------------------------------------------------------

TEST(slider_defaults) {
    fx::Slider s;
    CHECK_EQ(s.GetFxID(), std::string("Slider"));
    CHECK_EQ(fx::Slider::GetClassID(), std::string("Slider"));
    CHECK_EQ(s.GetWidth(), 200.0f);
    CHECK_EQ(s.GetHeight(), 40.0f);
    CHECK_EQ(s.GetValue(), 0.0f);
    CHECK_EQ(s.GetFraction(), 0.0f);
    CHECK_EQ(s.GetLowerBound(), 0.0f);
    CHECK_EQ(s.GetUpperBound(), 1.0f);
    CHECK(s.IsLowerBoundEnabled());
    CHECK(s.IsUpperBoundEnabled());
}

// --- Value and fraction ----------------------------------------------

TEST(slider_fraction_follows_the_bounds) {
    fx::Slider s;
    s.SetUpperBound(20.0f);
    s.SetLowerBound(10.0f);
    s.SetFraction(0.5f);
    CHECK_EQ(s.GetValue(), 15.0f);
    CHECK_EQ(s.GetFraction(), 0.5f);
    s.SetValue(12.5f);
    CHECK_EQ(s.GetFraction(), 0.25f);
}

TEST(slider_value_is_clamped_to_the_bounds) {
    fx::Slider s;
    s.SetUpperBound(20.0f);
    s.SetLowerBound(10.0f);
    s.SetValue(50.0f);
    CHECK_EQ(s.GetValue(), 20.0f);
    s.SetValue(-50.0f);
    CHECK_EQ(s.GetValue(), 10.0f);
    s.SetFraction(3.0f);
    CHECK_EQ(s.GetValue(), 20.0f);
    s.SetFraction(-3.0f);
    CHECK_EQ(s.GetValue(), 10.0f);
}

TEST(slider_rejects_nan) {
    fx::Slider s;
    s.SetValue(0.5f);
    CHECK_THROWS_AS(s.SetValue(NAN_F), std::invalid_argument);
    CHECK_THROWS_AS(s.SetFraction(NAN_F), std::invalid_argument);
    CHECK_EQ(s.GetValue(), 0.5f);
}

TEST(slider_fraction_is_0_without_a_range) {
    fx::Slider s;
    s.SetUpperBound(5.0f);
    s.SetLowerBound(5.0f);
    s.SetValue(5.0f);
    CHECK_EQ(s.GetFraction(), 0.0f);
    {
        CerrCapture quiet;
        s.SetLowerBound(10.0f);                            // inverted
    }
    CHECK_EQ(s.GetFraction(), 0.0f);
}

TEST(slider_fraction_stays_on_the_bar_after_the_bounds_change) {
    // New bounds don't re-clamp the value, but the handle mustn't leave the bar.
    fx::Slider s;
    s.SetValue(1.0f);
    s.SetUpperBound(0.5f);
    CHECK_EQ(s.GetValue(), 1.0f);
    CHECK_EQ(s.GetFraction(), 1.0f);
}

TEST(slider_bounds_cannot_be_disabled) {
    fx::Slider s;
    CHECK_THROWS_AS(s.DisableUpperBound(), std::invalid_argument);
    CHECK_THROWS_AS(s.DisableLowerBound(), std::invalid_argument);
    CHECK(s.IsUpperBoundEnabled());
    CHECK(s.IsLowerBoundEnabled());
}

TEST(slider_on_change_only_when_the_value_changes) {
    fx::Slider s;
    Watch(s.onChange);
    s.SetFraction(0.0f);
    CHECK(!s.onChange.IsArmed());
    s.SetFraction(0.5f);
    CHECK(s.onChange.IsArmed());
}

TEST(slider_on_change_not_past_a_bound) {
    fx::Slider s;
    s.SetValue(1.0f);
    Watch(s.onChange);
    s.SetValue(5.0f);
    CHECK(!s.onChange.IsArmed());
}

// --- Clicking --------------------------------------------------------

TEST(slider_click_moves_the_handle_there) {
    fx::Slider s;
    Click(s, 50.0f);
    CHECK_EQ(s.GetFraction(), 0.25f);
    Click(s, 200.0f);
    CHECK_EQ(s.GetFraction(), 1.0f);
}

TEST(slider_click_follows_the_position) {
    fx::Slider s;
    s.SetXY(100.0f, 100.0f);
    Click(s, 150.0f, 120.0f);
    CHECK_EQ(s.GetFraction(), 0.25f);
}

TEST(slider_click_past_the_ends_goes_to_the_bound) {
    fx::Slider s;
    s.SetUpperBound(20.0f);
    s.SetLowerBound(10.0f);
    Click(s, 210.0f);                                      // on the handle, past the bar
    CHECK_EQ(s.GetValue(), 20.0f);
    Click(s, -10.0f);
    CHECK_EQ(s.GetValue(), 10.0f);
}

TEST(slider_click_with_no_width_does_nothing) {
    fx::Slider s;
    s.SetValue(0.5f);
    s.SetWidth(0.0f);
    Watch(s.onChange);
    Click(s, 0.0f);
    CHECK_EQ(s.GetValue(), 0.5f);
    CHECK(!s.onChange.IsArmed());
}

// --- Following hover -----------------------------------------------

TEST(slider_does_not_follow_hover_by_default) {
    fx::Slider s;
    CHECK(!s.IsFollowingHover());
    s.DoHoverAction(0.0f, {100.0f, 20.0f});
    CHECK_EQ(s.GetFraction(), 0.0f);
}

TEST(slider_following_hover_moves_the_handle_to_the_cursor) {
    fx::Slider s;
    s.DoFollowHover();
    CHECK(s.IsFollowingHover());
    s.DoHoverAction(0.0f, {50.0f, 20.0f});
    CHECK_EQ(s.GetFraction(), 0.25f);
    s.DoHoverAction(0.0f, {300.0f, 20.0f});                // clamped
    CHECK_EQ(s.GetFraction(), 1.0f);
}

TEST(slider_follow_hover_quartet) {
    fx::Slider s;
    s.SetFollowingHover(true);
    CHECK(s.IsFollowingHover());
    s.DoNotFollowHover();
    CHECK(!s.IsFollowingHover());
    s.DoHoverAction(0.0f, {100.0f, 20.0f});
    CHECK_EQ(s.GetFraction(), 0.0f);
    s.SetFollowingHover(false);
    CHECK(!s.IsFollowingHover());
}

TEST(slider_following_hover_with_no_width_does_nothing) {
    fx::Slider s;
    s.SetValue(0.5f);
    s.SetWidth(0.0f);
    s.DoFollowHover();
    s.DoHoverAction(0.0f, {0.0f, 20.0f});
    CHECK_EQ(s.GetValue(), 0.5f);
}

// --- Hit area and totals ---------------------------------------------

TEST(slider_hit_area_covers_the_handle_past_the_ends) {
    fx::Slider s;                                          // handle radius 20
    CHECK(s.WasIClicked({-20.0f, 20.0f}));
    CHECK(!s.WasIClicked({-20.5f, 20.0f}));
    CHECK(s.WasIClicked({220.0f, 20.0f}));
    CHECK(!s.WasIClicked({220.5f, 20.0f}));
}

TEST(slider_hit_area_is_the_height_when_the_handle_fits) {
    fx::Slider s;
    s.SetHandleRadius(15.0f);
    CHECK(s.WasIClicked({100.0f, 0.0f}));
    CHECK(s.WasIClicked({100.0f, 40.0f}));
    CHECK(!s.WasIClicked({100.0f, -0.5f}));
    CHECK(!s.WasIClicked({100.0f, 40.5f}));
}

TEST(slider_hit_area_is_the_handle_when_it_is_taller) {
    fx::Slider s;
    s.SetHandleRadius(30.0f);                              // 60 tall, centred on y 20
    CHECK(s.WasIClicked({100.0f, -10.0f}));
    CHECK(s.WasIClicked({100.0f, 50.0f}));
    CHECK(!s.WasIClicked({100.0f, -10.5f}));
    CHECK(!s.WasIClicked({100.0f, 50.5f}));
}

TEST(slider_totals_count_the_handle) {
    fx::Slider s;
    const float b = 2.0f * s.border.GetThickness();
    CHECK_EQ(s.GetTotalWidth(), 200.0f + 40.0f + b);
    CHECK_EQ(s.GetTotalHeight(), 40.0f + b);               // the handle just fits
    s.SetHandleRadius(30.0f);
    CHECK_EQ(s.GetTotalWidth(), 200.0f + 60.0f + b);
    CHECK_EQ(s.GetTotalHeight(), 60.0f + b);
}

// --- Setters ---------------------------------------------------------

TEST(slider_bar_thickness_must_be_in_0_to_1) {
    fx::Slider s;
    CHECK_THROWS_AS(s.SetBarThickness(-0.5f), std::invalid_argument);
    CHECK_THROWS_AS(s.SetBarThickness(1.5f), std::invalid_argument);
    CHECK_THROWS_AS(s.SetBarThickness(NAN_F), std::invalid_argument);
    CHECK_EQ(s.GetBarThickness(), 0.25f);
    s.SetBarThickness(1.0f);
    CHECK_EQ(s.GetBarThickness(), 1.0f);
    s.SetBarThickness(0.0f);                               // hides the bar
    CHECK_EQ(s.GetBarThickness(), 0.0f);
}

TEST(slider_radii_must_be_non_negative) {
    fx::Slider s;
    CHECK_THROWS_AS(s.SetHandleRadius(-1.0f), std::invalid_argument);
    CHECK_THROWS_AS(s.SetHandleRadius(NAN_F), std::invalid_argument);
    CHECK_THROWS_AS(s.SetSmallerCircleRadius(-1.0f), std::invalid_argument);
    CHECK_THROWS_AS(s.SetSmallerCircleRadius(NAN_F), std::invalid_argument);
    CHECK_EQ(s.GetHandleRadius(), 20.0f);
    CHECK_EQ(s.GetSmallerCircleRadius(), 10.0f);
}

TEST(slider_warns_when_the_smaller_circle_covers_the_handle) {
#ifdef NDEBUG
    SKIP("CPPFX_WARN compiles to nothing under NDEBUG");
#else
    fx::Slider s;
    {
        CerrCapture cap;
        s.SetHandleRadius(5.0f);
        CHECK(cap.Contains("covers the handle"));
    }
    {
        CerrCapture cap;
        s.SetHandleRadius(20.0f);
        CHECK(cap.Empty());
    }
    {
        CerrCapture cap;
        s.SetSmallerCircleRadius(25.0f);
        CHECK(cap.Contains("covers the handle"));
    }
#endif
}

TEST(slider_no_warning_when_the_smaller_circle_is_not_drawn) {
#ifdef NDEBUG
    SKIP("CPPFX_WARN compiles to nothing under NDEBUG");
#else
    fx::Slider s;
    CerrCapture cap;
    s.SetSmallerCircleRadius(0.0f);
    s.SetHandleRadius(0.0f);
    CHECK(cap.Empty());
#endif
}

// --- GUI -------------------------------------------------------------

TEST(slider_can_be_added_to_the_gui) {
    fx::GUI gui;
    fx::Slider* a = gui.AddSlider();
    fx::Slider* b = gui.AddSlider("mine");
    CHECK_EQ(a->GetID(), std::string("GUI_AUTO_Slider_0"));
    CHECK(gui.GetSlider("mine") == b);
    CHECK_EQ(gui.GetTotalItemCount("Slider"), (size_t)2);
}
