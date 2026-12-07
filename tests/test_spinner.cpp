#include "harness.hpp"

#include <CPPFX/CPPFX.hpp>

#include <algorithm>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

/**********************************************************************
 *  Tests for Spinner and EditableSpinner.
 *
 *  Headless: nothing here draws. Button presses go through the real
 *  DoFocusAction(elapsedTime, mousePosition) with a point on the button.
 *  With the default geometry (x 0, y 0, 200 x 100, border 2, buttons
 *  75 wide), the increment button covers y 0-50 and the decrement one
 *  y 50-100, both from x 202.
 *
 *  Typing is done with TextItem's own editing functions, as in
 *  test_numeric.cpp.
 **********************************************************************/

namespace fx = CPPFX;

namespace {

constexpr float NAN_F = std::numeric_limits<float>::quiet_NaN();
constexpr float INF_F = std::numeric_limits<float>::infinity();
constexpr float MAX_F = std::numeric_limits<float>::max();

constexpr Vector2 UP_BUTTON   = {240.0f, 25.0f};
constexpr Vector2 DOWN_BUTTON = {240.0f, 75.0f};
constexpr Vector2 TEXT_AREA   = {100.0f, 50.0f};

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

/// Clicks a button, then fires its onClick the way the GUI would after the focus actions.
void Up(fx::Spinner& s, int times = 1) {
    for (int i = 0; i < times; ++i) {
        s.DoFocusAction(0.0f, UP_BUTTON);
        s.incrementButton.onClick.Do();
    }
}

void Down(fx::Spinner& s, int times = 1) {
    for (int i = 0; i < times; ++i) {
        s.DoFocusAction(0.0f, DOWN_BUTTON);
        s.decrementButton.onClick.Do();
    }
}

/// Clicks the text area and replaces the text.
void Type(fx::EditableSpinner& s, const std::string& text) {
    s.DoFocusAction(0.0f, TEXT_AREA);
    s.editArea.TextField::ClearText();
    for (unsigned char c : text) s.editArea.AppendAtBack(c);
}

// Access is checked when substituting, so these test what's hidden without a hard error.
template <class T> concept SeesNumberFormat = requires(T& f) { f.numberFormat; };
template <class T> concept SeesSetValue     = requires(T& f) { f.SetValue(1.0f); };
template <class T> concept SeesSetText      = requires(T& f) { f.SetText("1"); };
template <class T> concept SeesBoundSetters = requires(T& f) { f.SetUpperBound(1.0f); };
template <class T> concept SeesEnabling     = requires(T& f) { f.DisableLowerBound(); };
template <class T> concept SeesClamp        = requires(T& f) { f.Clamp(); };
template <class T> concept SeesGetters      = requires(const T& f) { f.GetValue(); f.GetUpperBound(); f.IsUpperBoundEnabled(); };

}

// --- Spinner: basics ---

TEST(spinner_identifies_itself) {
    fx::Spinner s;
    CHECK_EQ(s.GetFxID(), std::string("Spinner"));
    CHECK_EQ(s.GetValue(), 0.0f);
    CHECK_EQ(s.GetStep(), 1.0f);
    CHECK(!s.IsUpperBoundEnabled());
    CHECK(!s.IsLowerBoundEnabled());
}

TEST(spinner_construction_arms_nothing) {
    fx::Spinner s;
    CHECK(!s.HasArmedCallbacks());
}

TEST(spinner_buttons_step) {
    fx::Spinner s;
    Up(s);
    CHECK_EQ(s.GetValue(), 1.0f);
    Down(s, 3);
    CHECK_EQ(s.GetValue(), -2.0f);
}

// --- Spinner: drift ---

TEST(spinner_hundred_small_steps_land_exactly) {
    fx::Spinner s;
    s.SetStep(0.01f);
    Up(s, 100);
    CHECK_EQ(s.GetValue(), 1.0f);
    Down(s, 100);
    CHECK_EQ(s.GetValue(), 0.0f);
}

TEST(spinner_tenths_reach_the_bound_exactly) {
    fx::Spinner s;
    s.SetLowerBound(0.0f);
    s.SetUpperBound(1.0f);
    s.SetStep(0.1f);
    Up(s, 10);
    CHECK_EQ(s.GetValue(), 1.0f);
    CHECK(s.IsAtUpperBound());
}

TEST(spinner_steps_stay_exact_at_high_precision) {
    fx::Spinner s;
    s.numberFormat.SetPrecision(fx::NumberFormat::MAX_PRECISION); // rounding to the format can't hide drift here
    s.SetStep(0.1f);
    Up(s, 100);
    CHECK_EQ(s.GetValue(), 10.0f);
}

// --- Spinner: grid ---

TEST(spinner_off_grid_value_goes_to_the_next_grid_value) {
    fx::Spinner s;
    s.SetStep(5.0f);
    s.SetValue(7.0f);
    Up(s);
    CHECK_EQ(s.GetValue(), 10.0f);
    s.SetValue(8.0f);
    Up(s);
    CHECK_EQ(s.GetValue(), 10.0f);                                 // not 15 - nearest in that direction
    s.SetValue(7.0f);
    Down(s);
    CHECK_EQ(s.GetValue(), 5.0f);
}

TEST(spinner_off_grid_negative_values) {
    fx::Spinner s;
    s.SetStep(5.0f);
    s.SetValue(-7.0f);
    Up(s);
    CHECK_EQ(s.GetValue(), -5.0f);
    s.SetValue(-7.0f);
    Down(s);
    CHECK_EQ(s.GetValue(), -10.0f);
}

TEST(spinner_grid_counts_from_the_lower_bound) {
    fx::Spinner s;
    s.SetLowerBound(1.0f);
    s.SetStep(5.0f);
    s.SetValue(1.0f);
    Up(s);
    CHECK_EQ(s.GetValue(), 6.0f);
    s.SetValue(3.0f);
    Up(s);
    CHECK_EQ(s.GetValue(), 6.0f);
}

TEST(spinner_grid_counts_from_zero_when_the_lower_bound_is_disabled) {
    fx::Spinner s;
    s.SetLowerBound(1.0f);
    s.DisableLowerBound();
    s.SetStep(5.0f);
    s.SetValue(1.0f);
    Up(s);
    CHECK_EQ(s.GetValue(), 5.0f);
}

// --- Spinner: bounds and wrapping ---

TEST(spinner_stops_at_the_bounds) {
    fx::Spinner s;
    s.SetLowerBound(0.0f);
    s.SetUpperBound(10.0f);
    s.SetStep(3.0f);
    s.SetValue(9.0f);
    Up(s);
    CHECK_EQ(s.GetValue(), 10.0f);
    Up(s);
    CHECK_EQ(s.GetValue(), 10.0f);
    s.SetValue(1.0f);
    Down(s);
    CHECK_EQ(s.GetValue(), 0.0f);
    CHECK(s.IsAtLowerBound());
}

TEST(spinner_wraps_past_the_bounds) {
    fx::Spinner s;
    s.SetLowerBound(0.0f);
    s.SetUpperBound(10.0f);
    s.SetStep(3.0f);
    s.AllowWrap();
    s.SetValue(9.0f);
    Up(s);
    CHECK_EQ(s.GetValue(), 0.0f);                                  // overshooting wraps, as before
    s.SetValue(10.0f);
    Up(s);
    CHECK_EQ(s.GetValue(), 0.0f);
    Down(s);
    CHECK_EQ(s.GetValue(), 10.0f);
}

TEST(spinner_drifted_bound_still_steps_up_to_it_before_wrapping) {
    fx::Spinner s;
    s.SetLowerBound(0.0f);
    s.SetUpperBound(1.0f);
    s.SetStep(0.1f);
    s.AllowWrap();
    Up(s, 10);
    CHECK_EQ(s.GetValue(), 1.0f);
    Up(s);
    CHECK_EQ(s.GetValue(), 0.0f);
}

TEST(spinner_wrapping_needs_both_bounds) {
    fx::Spinner s;
    s.SetUpperBound(10.0f);
    s.AllowWrap();
    s.SetValue(10.0f);
    Up(s);
    CHECK_EQ(s.GetValue(), 10.0f);
}

TEST(spinner_does_not_throw_stepping_past_the_float_range) {
    fx::Spinner s;
    s.SetValue(MAX_F);
    s.SetStep(MAX_F);
    Up(s);
    CHECK_EQ(s.GetValue(), MAX_F);
}

// --- Spinner: SetValue ---

TEST(spinner_set_value_clamps) {
    fx::Spinner s;
    s.SetLowerBound(0.0f);
    s.SetUpperBound(10.0f);
    s.SetValue(15.0f);
    CHECK_EQ(s.GetValue(), 10.0f);
    s.SetValue(-3.0f);
    CHECK_EQ(s.GetValue(), 0.0f);
}

TEST(spinner_set_value_rounds_to_the_precision) {
    fx::Spinner s;
    s.SetValue(2.346f);
    CHECK_EQ(s.GetValue(), 2.35f);
    s.numberFormat.SetPrecision(0);
    s.SetValue(2.6f);
    CHECK_EQ(s.GetValue(), 3.0f);
}

TEST(spinner_set_value_rejects_nan_and_infinity) {
    fx::Spinner s;
    s.SetValue(4.0f);
    CHECK_THROWS_AS(s.SetValue(NAN_F), std::invalid_argument);
    CHECK_THROWS_AS(s.SetValue(INF_F), std::invalid_argument);
    CHECK(!s.SetValueSafe(NAN_F));
    s.SetUpperBound(10.0f);
    CHECK_THROWS_AS(s.SetValue(INF_F), std::invalid_argument);    // not clamped to the bound
    CHECK_EQ(s.GetValue(), 4.0f);
}

TEST(spinner_on_change_only_when_the_value_changes) {
    fx::Spinner s;
    Watch(s.onChange);
    s.SetValue(0.0f);
    CHECK(!s.onChange.IsArmed());
    s.SetValue(0.001f);                                            // rounds back to 0
    CHECK(!s.onChange.IsArmed());
    Up(s);
    CHECK(s.onChange.IsArmed());
}

TEST(spinner_on_change_not_at_a_bound) {
    fx::Spinner s;
    s.SetUpperBound(1.0f);
    s.SetValue(1.0f);
    Watch(s.onChange);
    Up(s);
    CHECK(!s.onChange.IsArmed());
}

// --- Spinner: SetStep ---

TEST(spinner_step_must_be_positive_and_finite) {
    fx::Spinner s;
    CHECK_THROWS_AS(s.SetStep(0.0f), std::invalid_argument);
    CHECK_THROWS_AS(s.SetStep(-1.0f), std::invalid_argument);
    CHECK_THROWS_AS(s.SetStep(NAN_F), std::invalid_argument);
    CHECK_THROWS_AS(s.SetStep(INF_F), std::invalid_argument);
    CHECK_EQ(s.GetStep(), 1.0f);
}

TEST(spinner_step_finer_than_the_precision_warns) {
#ifdef NDEBUG
    SKIP("CPPFX_WARN compiles to nothing under NDEBUG");
#else
    fx::Spinner s;
    {
        CerrCapture cap;
        s.SetStep(0.001f);
        CHECK(cap.Contains("precision"));
    }
    {
        CerrCapture cap;
        s.SetStep(0.25f);
        CHECK(cap.Empty());
    }
#endif
}

TEST(spinner_step_bigger_than_the_range_warns) {
#ifdef NDEBUG
    SKIP("CPPFX_WARN compiles to nothing under NDEBUG");
#else
    fx::Spinner s;
    s.SetLowerBound(0.0f);
    s.SetUpperBound(5.0f);
    CerrCapture cap;
    s.SetStep(6.0f);
    CHECK(cap.Contains("range"));
#endif
}

// --- NumericBounds: current value at a bound ---

TEST(at_bound_on_the_current_value) {
    fx::Spinner s;
    s.SetValue(10.0f);
    CHECK(!s.IsAtUpperBound());                                    // disabled
    s.SetUpperBound(10.0f);
    CHECK(s.IsAtUpperBound());
    s.numberFormat.SetPrecision(fx::NumberFormat::MAX_PRECISION);
    s.SetValue(9.9999994f);
    CHECK(s.IsAtUpperBound());                                     // one step of drift still counts
    CHECK(!s.IsAtLowerBound());
}

TEST(number_format_equality) {
    fx::NumberFormat a, b;
    CHECK(a == b);
    b.SetPrecision(3);
    CHECK(a != b);
    b.SetPrecision(2);
    b.SetTrailingZeros(fx::NumberFormat::KEEP);
    CHECK(a != b);
}

// --- EmbeddedNumericField ---

static_assert(!SeesNumberFormat<fx::EmbeddedNumericField>);
static_assert(!SeesSetValue<fx::EmbeddedNumericField>);
static_assert(!SeesSetText<fx::EmbeddedNumericField>);
static_assert(!SeesBoundSetters<fx::EmbeddedNumericField>);
static_assert(!SeesEnabling<fx::EmbeddedNumericField>);
static_assert(!SeesClamp<fx::EmbeddedNumericField>);
static_assert(SeesGetters<fx::EmbeddedNumericField>);
static_assert(SeesNumberFormat<fx::NumericField> && SeesSetValue<fx::NumericField>); // the probes themselves work

// --- EditableSpinner ---

TEST(editable_spinner_starts_showing_zero) {
    fx::EditableSpinner s;
    CHECK_EQ(s.GetFxID(), std::string("EditableSpinner"));
    CHECK_EQ(s.editArea.GetText(), std::string("0"));
    CHECK(!s.HasArmedCallbacks());
}

TEST(editable_spinner_buttons_update_the_text) {
    fx::EditableSpinner s;
    s.SetStep(0.5f);
    Up(s, 3);
    CHECK_EQ(s.GetValue(), 1.5f);
    CHECK_EQ(s.editArea.GetText(), std::string("1.50"));
    CHECK_EQ(s.editArea.GetValue(), 1.5f);
}

TEST(editable_spinner_reads_typed_text_before_a_button_press) {
    fx::EditableSpinner s;
    Type(s, "5");
    Up(s);
    CHECK_EQ(s.GetValue(), 6.0f);
    CHECK_EQ(s.editArea.GetText(), std::string("6"));
    CHECK(!s.editArea.IsFocused());
}

TEST(editable_spinner_reads_typed_text_on_defocus) {
    fx::EditableSpinner s;
    Watch(s.onChange);
    Type(s, "2.5");
    s.Defocus();
    CHECK_EQ(s.GetValue(), 2.5f);
    CHECK_EQ(s.editArea.GetText(), std::string("2.50"));
    CHECK(s.onChange.IsArmed());
}

TEST(editable_spinner_clamps_typed_text) {
    fx::EditableSpinner s;
    s.SetUpperBound(10.0f);
    Type(s, "50");
    s.Defocus();
    CHECK_EQ(s.GetValue(), 10.0f);
    CHECK_EQ(s.editArea.GetText(), std::string("10"));
}

TEST(editable_spinner_keeps_the_value_on_invalid_text) {
    fx::EditableSpinner s;
    s.SetValue(3.0f);
    Watch(s.editArea.onInvalidInput);
    Type(s, "12abc");
    s.Defocus();
    CHECK_EQ(s.GetValue(), 3.0f);
    CHECK_EQ(s.editArea.GetText(), std::string("3"));
    CHECK(s.editArea.onInvalidInput.IsArmed());
}

TEST(editable_spinner_shows_the_value_again_after_empty_text) {
    fx::EditableSpinner s;
    s.SetValue(4.0f);
    Type(s, "");
    s.Defocus();
    CHECK_EQ(s.GetValue(), 4.0f);
    CHECK_EQ(s.editArea.GetText(), std::string("4"));
}

TEST(editable_spinner_defocus_without_editing_reads_nothing) {
    fx::EditableSpinner s;
    s.SetValue(4.0f);
    s.editArea.AppendAtBack('9');                                  // text changed without focusing the field
    Watch(s.onChange);
    s.Defocus();
    CHECK_EQ(s.GetValue(), 4.0f);
    CHECK(!s.onChange.IsArmed());
}

TEST(editable_spinner_click_beside_the_parts_reads_the_text) {
    fx::EditableSpinner s;
    Type(s, "7");
    s.DoFocusAction(0.0f, {201.0f, 50.0f});                        // the gap between field and buttons
    CHECK_EQ(s.GetValue(), 7.0f);
    CHECK(!s.editArea.IsFocused());
}

TEST(editable_spinner_bounds_reach_the_field) {
    fx::EditableSpinner s;
    s.SetUpperBound(10.0f);
    s.SetLowerBound(-2.0f);
    s.DoPassiveAction(0.0f);
    CHECK_EQ(s.editArea.GetUpperBound(), 10.0f);
    CHECK_EQ(s.editArea.GetLowerBound(), -2.0f);
    CHECK(s.editArea.IsUpperBoundEnabled());
    s.DisableUpperBound();
    s.DoPassiveAction(0.0f);
    CHECK(!s.editArea.IsUpperBoundEnabled());
    s.EnableUpperBound();
    s.DoPassiveAction(0.0f);
    CHECK(s.editArea.IsUpperBoundEnabled());
}

TEST(editable_spinner_bounds_warn_once) {
#ifdef NDEBUG
    SKIP("CPPFX_WARN compiles to nothing under NDEBUG");
#else
    fx::EditableSpinner s;
    s.SetUpperBound(1.0f);
    CerrCapture cap;
    s.SetLowerBound(5.0f);
    const std::string out = cap.out.str();
    CHECK(out.find("below") != std::string::npos);
    CHECK_EQ(out.find("below"), out.rfind("below"));               // the field doesn't warn again
#endif
}

TEST(editable_spinner_number_format_reaches_the_field) {
    fx::EditableSpinner s;
    s.numberFormat.SetPrecision(3);
    s.SetValue(1.2346f);
    CHECK_EQ(s.GetValue(), 1.235f);
    CHECK_EQ(s.editArea.GetText(), std::string("1.235"));
}

TEST(editable_spinner_picks_up_a_format_change_on_the_next_frame) {
    fx::EditableSpinner s;
    s.numberFormat.SetPrecision(3);
    s.SetValue(1.235f);
    Watch(s.onChange);
    s.numberFormat.SetPrecision(1);
    s.DoPassiveAction(0.0f);
    CHECK_EQ(s.editArea.GetText(), std::string("1.2"));
    CHECK_EQ(s.GetValue(), 1.2f);
    CHECK(s.onChange.IsArmed());                                   // rounding changed the value
}

TEST(editable_spinner_waits_with_a_format_change_while_typing) {
    fx::EditableSpinner s;
    Type(s, "8");
    s.numberFormat.SetPrecision(0);
    s.DoPassiveAction(0.0f);
    CHECK_EQ(s.editArea.GetText(), std::string("8"));
    CHECK(s.editArea.IsFocused());
    s.Defocus();
    s.DoPassiveAction(0.0f);
    CHECK_EQ(s.GetValue(), 8.0f);
}

TEST(editable_spinner_collects_the_fields_callbacks) {
    fx::EditableSpinner s;
    std::vector<fx::Callback*> out;
    s.GetCallbacks(out);
    CHECK(std::ranges::find(out, &s.editArea.onInvalidInput) != out.end());
    CHECK(std::ranges::find(out, &s.editArea.onSubmit) != out.end());
}
