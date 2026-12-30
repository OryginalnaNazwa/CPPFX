#include "harness.hpp"

#include <CPPFX/CPPFX.hpp>

#include <cmath>
#include <iostream>
#include <limits>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>

/**********************************************************************
 *  Tests for NumericValue, NumericBounds, NumberFormat and NumericField.
 *
 *  Headless: nothing here draws. Text widgets measure through Font,
 *  which returns zero sizes before InitWindow, so NumericField can be
 *  built and edited without a window.
 *
 *  Keystrokes can't be faked without a window, so typing is done with
 *  TextItem's own editing functions (AppendAtBack, ClearText). Those arm
 *  onChange directly, outside NumericField::DoFocusAction's guard, so
 *  tests about onChange disarm it after "typing".
 *
 *  NumericValue and NumericBounds have protected constructors, so the
 *  probes below make them concrete. They name Item themselves because
 *  it's a virtual base.
 **********************************************************************/

namespace fx = CPPFX;

namespace {

constexpr float FLT_EPS = std::numeric_limits<float>::epsilon();
constexpr float NAN_F   = std::numeric_limits<float>::quiet_NaN();
constexpr float INF_F   = std::numeric_limits<float>::infinity();
constexpr float MAX_F   = std::numeric_limits<float>::max();

struct ValueProbe : fx::NumericValue {
    ValueProbe() : Item("ValueProbe") {}
    using Item::SetID;
    void DrawMyself() const override {}
    void DoFocusAction(float) override {}
};

/// Counts SetValue calls, to check that SetValueSafe goes through the override.
struct CountingProbe : fx::NumericValue {
    int calls = 0;
    CountingProbe() : Item("CountingProbe") {}
    void SetValue(float v) override { ++calls; fx::NumericValue::SetValue(v); }
    void DrawMyself() const override {}
    void DoFocusAction(float) override {}
};

struct BoundsProbe : fx::NumericBounds {
    BoundsProbe() : Item("BoundsProbe") {}
    using Item::SetID;
    void DrawMyself() const override {}
    void DoFocusAction(float) override {}
};

struct LockedProbe : fx::NumericBoundsLocked {
    LockedProbe() : Item("LockedProbe") {}
    using Item::SetID;
    void DrawMyself() const override {}
    void DoFocusAction(float) override {}
};

struct FieldProbe : fx::NumericField {
    FieldProbe() : Item("NumericField") {}
    using Item::SetID;
};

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

/// Simulates typing: replaces the text through TextItem's editing functions.
void Type(fx::NumericField& f, const std::string& text) {
    f.Focus();
    f.TextField::ClearText();
    for (unsigned char c : text) f.AppendAtBack(c);
}

std::string Fmt(float v, int precision, fx::NumberFormat::TrailingZeros zeros) {
    return fx::NumberFormat::Format(v, precision, zeros);
}

using Z = fx::NumberFormat::TrailingZeros;

}

// =====================================================================
// NumericValue
// =====================================================================

TEST(numeric_value_starts_at_zero) {
    ValueProbe v;
    CHECK_EQ(v.GetValue(), 0.0f);
}

TEST(numeric_value_sets_and_gets) {
    ValueProbe v;
    v.SetValue(12.5f);
    CHECK_EQ(v.GetValue(), 12.5f);
    v.SetValue(-3.0f);
    CHECK_EQ(v.GetValue(), -3.0f);
}

TEST(numeric_value_accepts_the_float_extremes) {
    ValueProbe v;
    v.SetValue(MAX_F);
    CHECK_EQ(v.GetValue(), MAX_F);
    v.SetValue(std::numeric_limits<float>::lowest());
    CHECK_EQ(v.GetValue(), std::numeric_limits<float>::lowest());
    v.SetValue(std::numeric_limits<float>::denorm_min());   // finite, so valid
    CHECK_EQ(v.GetValue(), std::numeric_limits<float>::denorm_min());
}

TEST(numeric_value_rejects_nan_and_infinities) {
    ValueProbe v;
    v.SetValue(7.0f);
    CHECK_THROWS_AS(v.SetValue(NAN_F), std::invalid_argument);
    CHECK_THROWS_AS(v.SetValue(INF_F), std::invalid_argument);
    CHECK_THROWS_AS(v.SetValue(-INF_F), std::invalid_argument);
    CHECK_EQ(v.GetValue(), 7.0f);                          // untouched by the throws
}

TEST(numeric_value_error_names_the_widget_once) {
    ValueProbe v;
    v.SetID("probe");
    std::string message;
    try { v.SetValue(NAN_F); } catch (const std::invalid_argument& e) { message = e.what(); }
    CHECK_EQ(message, std::string("In ValueProbe probe: value must be a finite number."));
}

TEST(numeric_value_safe_set_reports_what_it_did) {
    ValueProbe v;
    CHECK(v.SetValueSafe(4.0f));
    CHECK_EQ(v.GetValue(), 4.0f);
    CHECK(!v.SetValueSafe(NAN_F));
    CHECK(!v.SetValueSafe(INF_F));
    CHECK(!v.SetValueSafe(-INF_F));
    CHECK_EQ(v.GetValue(), 4.0f);
}

TEST(numeric_value_safe_set_goes_through_the_override) {
    CountingProbe v;
    v.SetValueSafe(1.0f);
    CHECK_EQ(v.calls, 1);
    v.SetValueSafe(NAN_F);                                 // rejected before reaching SetValue
    CHECK_EQ(v.calls, 1);
}

TEST(numeric_value_arms_on_change_only_when_the_value_changes) {
    ValueProbe v;
    Watch(v.onChange);
    v.SetValue(0.0f);                                      // same as the start
    CHECK(!v.onChange.IsArmed());
    v.SetValue(1.0f);
    CHECK(v.onChange.IsArmed());
    v.onChange.Disarm();
    v.SetValue(1.0f);
    CHECK(!v.onChange.IsArmed());
}

TEST(numeric_value_negative_zero_is_not_a_change) {
    ValueProbe v;
    Watch(v.onChange);
    v.SetValue(-0.0f);                                     // -0 == 0 in IEEE
    CHECK(!v.onChange.IsArmed());
}

TEST(numeric_value_failed_set_does_not_arm) {
    ValueProbe v;
    Watch(v.onChange);
    CHECK_THROWS_AS(v.SetValue(NAN_F), std::invalid_argument);
    CHECK(!v.onChange.IsArmed());
}

TEST(numeric_value_validity) {
    CHECK(fx::NumericValue::IsValidValue(0.0f));
    CHECK(fx::NumericValue::IsValidValue(-0.0f));
    CHECK(fx::NumericValue::IsValidValue(MAX_F));
    CHECK(fx::NumericValue::IsValidValue(std::numeric_limits<float>::denorm_min()));
    CHECK(!fx::NumericValue::IsValidValue(NAN_F));
    CHECK(!fx::NumericValue::IsValidValue(INF_F));
    CHECK(!fx::NumericValue::IsValidValue(-INF_F));
}

// --- AreNearlyEqual --------------------------------------------------

TEST(nearly_equal_exact_and_one_step_apart) {
    CHECK(fx::NumericValue::AreNearlyEqual(1.0f, 1.0f));
    CHECK(fx::NumericValue::AreNearlyEqual(1.0f, std::nextafter(1.0f, 2.0f)));
    CHECK(fx::NumericValue::AreNearlyEqual(10.0f, 9.9999994f));     // the Spinner case
    CHECK(!fx::NumericValue::AreNearlyEqual(1.0f, 1.001f));
}

TEST(nearly_equal_is_symmetric) {
    CHECK(fx::NumericValue::AreNearlyEqual(10.0f, 9.9999994f) == fx::NumericValue::AreNearlyEqual(9.9999994f, 10.0f));
    CHECK(fx::NumericValue::AreNearlyEqual(1e6f, 1e6f + 0.0625f) == fx::NumericValue::AreNearlyEqual(1e6f + 0.0625f, 1e6f));
}

TEST(nearly_equal_scales_with_magnitude) {
    // epsilon * 1e6 is about 0.12, so 1/16 apart counts as equal up there...
    CHECK(fx::NumericValue::AreNearlyEqual(1e6f, 1e6f + 0.0625f));
    // ...but never at 1, where the tolerance is epsilon itself.
    CHECK(!fx::NumericValue::AreNearlyEqual(1.0f, 1.0625f));
    // Large negatives scale the same way.
    CHECK(fx::NumericValue::AreNearlyEqual(-1e6f, -1e6f - 0.0625f));
}

TEST(nearly_equal_is_absolute_below_one) {
    // Below 1 the tolerance stays a flat epsilon (~1.2e-7), so tiny values
    // that differ by a factor of two still compare equal. Intended - the
    // tolerance is for drift near bounds, not for comparing tiny numbers.
    CHECK(fx::NumericValue::AreNearlyEqual(1e-8f, 2e-8f));
    CHECK(fx::NumericValue::AreNearlyEqual(0.0f, 1e-7f));
    CHECK(!fx::NumericValue::AreNearlyEqual(0.0f, 1e-6f));
}

TEST(nearly_equal_with_own_tolerance) {
    CHECK(fx::NumericValue::AreNearlyEqual(1.0f, 1.4f, 0.5f));
    CHECK(fx::NumericValue::AreNearlyEqual(1.0f, 1.5f, 0.5f));      // inclusive
    CHECK(!fx::NumericValue::AreNearlyEqual(1.0f, 1.6f, 0.5f));
    CHECK(fx::NumericValue::AreNearlyEqual(3.0f, 3.0f, 0.0f));      // zero tolerance is exact
    CHECK(!fx::NumericValue::AreNearlyEqual(3.0f, 3.0f, -1.0f));    // negative tolerance never matches
}

TEST(nearly_equal_never_matches_nan) {
    CHECK(!fx::NumericValue::AreNearlyEqual(NAN_F, NAN_F));
    CHECK(!fx::NumericValue::AreNearlyEqual(NAN_F, 1.0f));
}

TEST(nearly_equal_infinity_is_not_equal_to_itself) {
    // inf - inf is NaN, so even inf vs inf comes out false. Values are
    // always finite, so this only matters for direct calls.
    CHECK(!fx::NumericValue::AreNearlyEqual(INF_F, INF_F));
}

// --- StringToFloat ---------------------------------------------------

TEST(string_to_float_reads_plain_numbers) {
    CHECK(fx::NumericValue::StringToFloat("12.5") == std::optional<float>(12.5f));
    CHECK(fx::NumericValue::StringToFloat("-3") == std::optional<float>(-3.0f));
    CHECK(fx::NumericValue::StringToFloat("0") == std::optional<float>(0.0f));
    CHECK(fx::NumericValue::StringToFloat(".5") == std::optional<float>(0.5f));
    CHECK(fx::NumericValue::StringToFloat("5.") == std::optional<float>(5.0f));
    CHECK(fx::NumericValue::StringToFloat("007") == std::optional<float>(7.0f));
}

TEST(string_to_float_reads_exponents) {
    CHECK(fx::NumericValue::StringToFloat("1e3") == std::optional<float>(1000.0f));
    CHECK(fx::NumericValue::StringToFloat("2.5E-1") == std::optional<float>(0.25f));
    CHECK(fx::NumericValue::StringToFloat("3.4028235e38") == std::optional<float>(MAX_F));
}

TEST(string_to_float_rejects_junk) {
    CHECK(!fx::NumericValue::StringToFloat(""));
    CHECK(!fx::NumericValue::StringToFloat("."));
    CHECK(!fx::NumericValue::StringToFloat("-"));
    CHECK(!fx::NumericValue::StringToFloat("abc"));
    CHECK(!fx::NumericValue::StringToFloat("12abc"));       // trailing junk
    CHECK(!fx::NumericValue::StringToFloat("1.2.3"));
    CHECK(!fx::NumericValue::StringToFloat("12,5"));        // decimal comma
    CHECK(!fx::NumericValue::StringToFloat("0x10"));        // no hex
    CHECK(!fx::NumericValue::StringToFloat("1e"));
}

TEST(string_to_float_rejects_spaces) {
    CHECK(!fx::NumericValue::StringToFloat(" 5"));
    CHECK(!fx::NumericValue::StringToFloat("5 "));
}

TEST(string_to_float_accepts_a_leading_plus) {
    CHECK(fx::NumericValue::StringToFloat("+5") == std::optional<float>(5.0f));
    CHECK(fx::NumericValue::StringToFloat("+0.5") == std::optional<float>(0.5f));
    CHECK(fx::NumericValue::StringToFloat("+1e3") == std::optional<float>(1000.0f));
    CHECK(!fx::NumericValue::StringToFloat("+"));
    CHECK(!fx::NumericValue::StringToFloat("++5"));
    CHECK(!fx::NumericValue::StringToFloat("+-5"));
    CHECK(!fx::NumericValue::StringToFloat("+inf"));
}

TEST(string_to_float_rejects_non_finite_words) {
    CHECK(!fx::NumericValue::StringToFloat("nan"));
    CHECK(!fx::NumericValue::StringToFloat("NaN"));
    CHECK(!fx::NumericValue::StringToFloat("inf"));
    CHECK(!fx::NumericValue::StringToFloat("-inf"));
    CHECK(!fx::NumericValue::StringToFloat("infinity"));
}

TEST(string_to_float_rejects_overflow) {
    CHECK(!fx::NumericValue::StringToFloat("1e39"));
    CHECK(!fx::NumericValue::StringToFloat("-1e999"));
    CHECK(!fx::NumericValue::StringToFloat("99999999999999999999999999999999999999999"));
}

TEST(string_to_float_rejects_underflow) {
    // from_chars reports anything that underflows as out of range, so a
    // tiny number is rejected rather than read as 0.
    CHECK(!fx::NumericValue::StringToFloat("1e-50"));
}

TEST(string_to_float_keeps_negative_zero) {
    const std::optional<float> z = fx::NumericValue::StringToFloat("-0");
    CHECK(z.has_value());
    CHECK(z && *z == 0.0f && std::signbit(*z));
}

// --- Round -----------------------------------------------------------

TEST(round_to_snaps_to_the_grid) {
    CHECK_EQ(fx::NumericValue::Round(1.234f, 0.25f, 0.0f), 1.25f);
    CHECK_EQ(fx::NumericValue::Round(1.1f, 0.25f, 0.0f), 1.0f);
    CHECK_EQ(fx::NumericValue::Round(7.0f, 5.0f, 0.0f), 5.0f);
    CHECK_EQ(fx::NumericValue::Round(8.0f, 5.0f, 0.0f), 10.0f);
}

TEST(round_to_respects_the_origin) {
    // min 0.5, step 1: the grid is 0.5, 1.5, 2.5 - not whole numbers.
    CHECK_EQ(fx::NumericValue::Round(2.2f, 1.0f, 0.5f), 2.5f);
    CHECK_EQ(fx::NumericValue::Round(1.9f, 1.0f, 0.5f), 1.5f);
    CHECK_EQ(fx::NumericValue::Round(0.5f, 1.0f, 0.5f), 0.5f);
}

TEST(round_to_handles_negatives) {
    CHECK_EQ(fx::NumericValue::Round(-1.3f, 0.5f, 0.0f), -1.5f);
    CHECK_EQ(fx::NumericValue::Round(-1.2f, 0.5f, 0.0f), -1.0f);
}

TEST(round_to_breaks_ties_away_from_zero) {
    // std::round rounds halves away from zero.
    CHECK_EQ(fx::NumericValue::Round(0.125f, 0.25f, 0.0f), 0.25f);
    CHECK_EQ(fx::NumericValue::Round(-0.125f, 0.25f, 0.0f), -0.25f);
}

TEST(round_to_stops_step_drift) {
    // Plain accumulation: 100 steps of 0.01f end at 0.99999934, not 1.
    float drifted = 0.0f;
    for (int i = 0; i < 100; ++i) drifted += 0.01f;
    CHECK(drifted != 1.0f);

    float rounded = 0.0f;
    for (int i = 0; i < 100; ++i) rounded = fx::NumericValue::Round(rounded + 0.01f, 0.01f, 0.0f);
    CHECK_EQ(rounded, 1.0f);

    float tenths = 0.0f;
    for (int i = 0; i < 100; ++i) tenths = fx::NumericValue::Round(tenths + 0.1f, 0.1f, 0.0f);
    CHECK_EQ(tenths, 10.0f);
}

TEST(round_to_rejects_a_zero_step) {
    CHECK_THROWS_AS(fx::NumericValue::Round(1.0f, 0.0f, 0.0f), std::invalid_argument);
    CHECK_THROWS_AS(fx::NumericValue::Round(1.0f, -0.0f, 0.0f), std::invalid_argument);
}

TEST(round_to_rejects_non_finite_arguments) {
    CHECK_THROWS_AS(fx::NumericValue::Round(NAN_F, 1.0f, 0.0f), std::invalid_argument);
    CHECK_THROWS_AS(fx::NumericValue::Round(1.0f, INF_F, 0.0f), std::invalid_argument);
    CHECK_THROWS_AS(fx::NumericValue::Round(1.0f, 1.0f, -INF_F), std::invalid_argument);
}

TEST(round_to_a_negative_step_gives_the_same_grid) {
    CHECK_EQ(fx::NumericValue::Round(1.234f, -0.25f, 0.0f), 1.25f);
    CHECK_EQ(fx::NumericValue::Round(2.2f, -1.0f, 0.5f), 2.5f);
}

// --- SetValueFromString ----------------------------------------------

TEST(value_from_string_reads_numbers) {
    ValueProbe v;
    v.SetValueFromString("12.5");
    CHECK_EQ(v.GetValue(), 12.5f);
    v.SetValueFromString("-3e2");
    CHECK_EQ(v.GetValue(), -300.0f);
}

TEST(value_from_string_rejects_junk_and_keeps_the_value) {
    ValueProbe v;
    v.SetValue(4.0f);
    CHECK_THROWS_AS(v.SetValueFromString("abc"), std::invalid_argument);
    CHECK_THROWS_AS(v.SetValueFromString(""), std::invalid_argument);
    CHECK_THROWS_AS(v.SetValueFromString("nan"), std::invalid_argument);
    CHECK_THROWS_AS(v.SetValueFromString("1e39"), std::invalid_argument);
    CHECK_EQ(v.GetValue(), 4.0f);
}

TEST(value_from_string_error_quotes_the_text) {
    ValueProbe v;
    v.SetID("probe");
    std::string message;
    try { v.SetValueFromString("12a"); } catch (const std::invalid_argument& e) { message = e.what(); }
    CHECK_EQ(message, std::string("In ValueProbe probe: \"12a\" is not a number."));
}

TEST(value_from_string_goes_through_the_override) {
    CountingProbe v;
    v.SetValueFromString("1");
    CHECK_EQ(v.calls, 1);
}

// =====================================================================
// NumericBounds
// =====================================================================

TEST(bounds_start_disabled_at_0_and_100) {
    BoundsProbe b;
    CHECK(!b.IsUpperBoundEnabled());
    CHECK(!b.IsLowerBoundEnabled());
    CHECK_EQ(b.GetUpperBound(), 100.0f);
    CHECK_EQ(b.GetLowerBound(), 0.0f);
}

TEST(bounds_setting_enables) {
    BoundsProbe b;
    b.SetUpperBound(10.0f);
    CHECK(b.IsUpperBoundEnabled());
    CHECK(!b.IsLowerBoundEnabled());
    CHECK_EQ(b.GetUpperBound(), 10.0f);
    b.SetLowerBound(-10.0f);
    CHECK(b.IsLowerBoundEnabled());
    CHECK_EQ(b.GetLowerBound(), -10.0f);
}

TEST(bounds_disabling_keeps_the_value) {
    BoundsProbe b;
    b.SetUpperBound(10.0f);
    b.DisableUpperBound();
    CHECK(!b.IsUpperBoundEnabled());
    CHECK_EQ(b.GetUpperBound(), 10.0f);
    b.EnableUpperBound();
    CHECK(b.IsUpperBoundEnabled());
    CHECK_EQ(b.GetUpperBound(), 10.0f);

    b.SetLowerBound(-5.0f);
    b.SetLowerBoundEnabled(false);
    CHECK(!b.IsLowerBoundEnabled());
    CHECK_EQ(b.GetLowerBound(), -5.0f);
    b.SetLowerBoundEnabled(true);
    CHECK(b.IsLowerBoundEnabled());
}

TEST(bounds_reject_non_finite_values_and_change_nothing) {
    BoundsProbe b;
    CHECK_THROWS_AS(b.SetUpperBound(NAN_F), std::invalid_argument);
    CHECK_THROWS_AS(b.SetUpperBound(INF_F), std::invalid_argument);
    CHECK_THROWS_AS(b.SetLowerBound(-INF_F), std::invalid_argument);
    CHECK_THROWS_AS(b.SetLowerBound(NAN_F), std::invalid_argument);
    CHECK(!b.IsUpperBoundEnabled());                       // a failed set doesn't enable
    CHECK(!b.IsLowerBoundEnabled());
    CHECK_EQ(b.GetUpperBound(), 100.0f);
    CHECK_EQ(b.GetLowerBound(), 0.0f);
}

TEST(bounds_error_names_the_widget_once) {
    BoundsProbe b;
    b.SetID("probe");
    std::string message;
    try { b.SetUpperBound(NAN_F); } catch (const std::invalid_argument& e) { message = e.what(); }
    CHECK_EQ(message, std::string("In BoundsProbe probe: upper bound must be a finite number."));
}

// --- ClampValue ------------------------------------------------------

TEST(clamp_passes_through_with_no_bounds) {
    BoundsProbe b;
    CHECK_EQ(b.ClampValue(500.0f), 500.0f);                // disabled upper of 100 ignored
    CHECK_EQ(b.ClampValue(-500.0f), -500.0f);
}

TEST(clamp_uses_only_enabled_bounds) {
    BoundsProbe b;
    b.SetUpperBound(10.0f);
    CHECK_EQ(b.ClampValue(15.0f), 10.0f);
    CHECK_EQ(b.ClampValue(-15.0f), -15.0f);

    BoundsProbe c;
    c.SetLowerBound(-10.0f);
    CHECK_EQ(c.ClampValue(-15.0f), -10.0f);
    CHECK_EQ(c.ClampValue(15.0f), 15.0f);
}

TEST(clamp_with_both_bounds) {
    BoundsProbe b;
    b.SetLowerBound(0.0f);
    b.SetUpperBound(10.0f);
    CHECK_EQ(b.ClampValue(5.0f), 5.0f);
    CHECK_EQ(b.ClampValue(10.0f), 10.0f);                  // inclusive
    CHECK_EQ(b.ClampValue(0.0f), 0.0f);
    CHECK_EQ(b.ClampValue(10.5f), 10.0f);
    CHECK_EQ(b.ClampValue(-0.5f), 0.0f);
}

TEST(clamp_with_equal_bounds_pins_the_value) {
    BoundsProbe b;
    b.SetLowerBound(5.0f);
    b.SetUpperBound(5.0f);
    CHECK_EQ(b.ClampValue(0.0f), 5.0f);
    CHECK_EQ(b.ClampValue(9.0f), 5.0f);
    CHECK_EQ(b.ClampValue(5.0f), 5.0f);
}

TEST(clamp_with_inverted_bounds_returns_one_of_them) {
    // Documented: anything above the upper bound becomes it, everything
    // else becomes the lower bound.
    BoundsProbe b;
    {
        CerrCapture quiet;
        b.SetLowerBound(10.0f);
        b.SetUpperBound(0.0f);
    }
    CHECK_EQ(b.ClampValue(5.0f), 0.0f);                    // above the upper bound of 0
    CHECK_EQ(b.ClampValue(15.0f), 0.0f);
    CHECK_EQ(b.ClampValue(0.0f), 10.0f);                   // at the upper bound isn't above it
    CHECK_EQ(b.ClampValue(-5.0f), 10.0f);
}

TEST(clamp_to_uses_both_given_bounds) {
    CHECK_EQ(fx::NumericBounds::ClampTo(5.0f, 0.0f, 10.0f), 5.0f);
    CHECK_EQ(fx::NumericBounds::ClampTo(-1.0f, 0.0f, 10.0f), 0.0f);
    CHECK_EQ(fx::NumericBounds::ClampTo(11.0f, 0.0f, 10.0f), 10.0f);
    CHECK_EQ(fx::NumericBounds::ClampTo(10.0f, 0.0f, 10.0f), 10.0f);
}

TEST(clamp_to_leaves_a_side_open_with_infinity) {
    CHECK_EQ(fx::NumericBounds::ClampTo(MAX_F, 0.0f, INF_F), MAX_F);
    CHECK_EQ(fx::NumericBounds::ClampTo(-MAX_F, -INF_F, 10.0f), -MAX_F);
    CHECK_EQ(fx::NumericBounds::ClampTo(-5.0f, 0.0f, INF_F), 0.0f);
    CHECK_EQ(fx::NumericBounds::ClampTo(5.0f, -INF_F, INF_F), 5.0f);
}

TEST(clamp_to_with_inverted_bounds_returns_one_of_them) {
    CHECK_EQ(fx::NumericBounds::ClampTo(5.0f, 10.0f, 0.0f), 0.0f);
    CHECK_EQ(fx::NumericBounds::ClampTo(-5.0f, 10.0f, 0.0f), 10.0f);
}

TEST(clamp_value_ignores_a_disabled_bound_at_any_size) {
    // The disabled side is passed as infinity, so even the float extremes pass.
    BoundsProbe b;
    b.SetUpperBound(10.0f);
    CHECK_EQ(b.ClampValue(std::numeric_limits<float>::lowest()), std::numeric_limits<float>::lowest());
    b.DisableUpperBound();
    b.SetLowerBound(0.0f);
    CHECK_EQ(b.ClampValue(MAX_F), MAX_F);
}

TEST(clamp_applies_new_bounds_to_the_current_value) {
    BoundsProbe b;
    Watch(b.onChange);
    b.SetValue(50.0f);
    b.onChange.Disarm();
    b.SetUpperBound(10.0f);
    CHECK_EQ(b.GetValue(), 50.0f);                         // bounds alone don't move it
    b.Clamp();
    CHECK_EQ(b.GetValue(), 10.0f);
    CHECK(b.onChange.IsArmed());
}

TEST(clamp_inside_the_bounds_changes_nothing) {
    BoundsProbe b;
    Watch(b.onChange);
    b.SetLowerBound(0.0f);
    b.SetUpperBound(10.0f);
    b.SetValue(5.0f);
    b.onChange.Disarm();
    b.Clamp();
    CHECK_EQ(b.GetValue(), 5.0f);
    CHECK(!b.onChange.IsArmed());
}

TEST(clamp_ignores_disabled_bounds) {
    // Without the enabled check this would clamp to the default 0 - 100.
    BoundsProbe b;
    b.SetValue(500.0f);
    b.Clamp();
    CHECK_EQ(b.GetValue(), 500.0f);
}

TEST(clamp_lets_nan_through) {
    // Not a bug on its own: SetValue throws on what comes out.
    BoundsProbe b;
    b.SetLowerBound(0.0f);
    b.SetUpperBound(10.0f);
    CHECK(std::isnan(b.ClampValue(NAN_F)));
}

// --- IsValueAt*Bound -------------------------------------------------

TEST(at_bound_is_false_while_disabled) {
    BoundsProbe b;
    CHECK(!b.IsValueAtUpperBound(1000.0f));
    CHECK(!b.IsValueAtLowerBound(-1000.0f));
}

TEST(at_bound_counts_exact_and_beyond) {
    BoundsProbe b;
    b.SetUpperBound(10.0f);
    b.SetLowerBound(-10.0f);
    CHECK(b.IsValueAtUpperBound(10.0f));
    CHECK(b.IsValueAtUpperBound(11.0f));
    CHECK(!b.IsValueAtUpperBound(9.0f));
    CHECK(b.IsValueAtLowerBound(-10.0f));
    CHECK(b.IsValueAtLowerBound(-11.0f));
    CHECK(!b.IsValueAtLowerBound(-9.0f));
}

TEST(at_bound_absorbs_one_step_of_drift) {
    BoundsProbe b;
    b.SetUpperBound(10.0f);
    b.SetLowerBound(-10.0f);
    CHECK(b.IsValueAtUpperBound(9.9999994f));
    CHECK(b.IsValueAtLowerBound(-9.9999994f));
    CHECK(!b.IsValueAtUpperBound(9.999f));
}

TEST(at_bound_default_tolerance_misses_accumulated_drift) {
    // Known: 100 steps of 0.01f end 11 float steps short of 1, which the
    // default tolerance doesn't cover. The tolerance overload or Round does.
    BoundsProbe b;
    b.SetUpperBound(1.0f);
    float v = 0.0f;
    for (int i = 0; i < 100; ++i) v += 0.01f;
    CHECK(!b.IsValueAtUpperBound(v));
    CHECK(b.IsValueAtUpperBound(v, 0.005f));
}

TEST(at_bound_with_own_tolerance) {
    BoundsProbe b;
    b.SetUpperBound(10.0f);
    b.SetLowerBound(0.0f);
    CHECK(b.IsValueAtUpperBound(9.6f, 0.5f));
    CHECK(!b.IsValueAtUpperBound(9.4f, 0.5f));
    CHECK(b.IsValueAtLowerBound(0.4f, 0.5f));
    CHECK(!b.IsValueAtLowerBound(0.6f, 0.5f));
}

// --- inverted-bounds warning -----------------------------------------

TEST(bounds_warn_when_set_inverted) {
    BoundsProbe b;
    b.SetID("probe");
    b.SetLowerBound(50.0f);
    CerrCapture cerr;
    b.SetUpperBound(10.0f);
#ifndef NDEBUG
    CHECK(cerr.Contains("upper bound is below lower bound"));
    CHECK(cerr.Contains("BoundsProbe probe"));
#endif
}

TEST(bounds_do_not_warn_when_equal) {
    BoundsProbe b;
    b.SetLowerBound(5.0f);
    CerrCapture cerr;
    b.SetUpperBound(5.0f);
    CHECK(cerr.Empty());
}

TEST(bounds_do_not_warn_while_one_is_disabled) {
    BoundsProbe b;
    b.SetLowerBound(50.0f);
    b.DisableLowerBound();
    CerrCapture cerr;
    b.SetUpperBound(10.0f);
    CHECK(cerr.Empty());
}

TEST(bounds_warn_when_enabling_leaves_them_inverted) {
    BoundsProbe b;
    b.SetLowerBound(50.0f);
    b.DisableLowerBound();
    b.SetUpperBound(10.0f);
    CerrCapture cerr;
    b.EnableLowerBound();
#ifndef NDEBUG
    CHECK(cerr.Contains("upper bound is below lower bound"));
#endif
}

TEST(bounds_set_value_clamps_to_enabled_bounds) {
    BoundsProbe b;
    b.SetUpperBound(10.0f);
    b.SetValue(50.0f);
    CHECK_EQ(b.GetValue(), 10.0f);
    b.SetValue(-50.0f);                                    // lower bound is disabled
    CHECK_EQ(b.GetValue(), -50.0f);
    b.SetLowerBound(-10.0f);
    b.SetValue(-50.0f);
    CHECK_EQ(b.GetValue(), -10.0f);
}

TEST(bounds_set_value_still_rejects_non_finite_values) {
    BoundsProbe b;
    b.SetUpperBound(10.0f);
    b.SetValue(5.0f);
    CHECK_THROWS_AS(b.SetValue(NAN_F), std::invalid_argument);
    CHECK_THROWS_AS(b.SetValue(INF_F), std::invalid_argument); // not clamped to 10
    CHECK_EQ(b.GetValue(), 5.0f);
}

TEST(bounds_set_value_clamped_to_the_same_value_does_not_arm) {
    BoundsProbe b;
    b.SetUpperBound(10.0f);
    b.SetValue(10.0f);
    b.onChange.Set([] {});
    b.onChange.Disarm();
    b.SetValue(50.0f);
    CHECK(!b.onChange.IsArmed());
}

// --- NumericBoundsLocked ---------------------------------------------

TEST(locked_bounds_start_enabled_at_0_and_100) {
    LockedProbe b;
    CHECK(b.IsUpperBoundEnabled());
    CHECK(b.IsLowerBoundEnabled());
    CHECK_EQ(b.GetUpperBound(), 100.0f);
    CHECK_EQ(b.GetLowerBound(), 0.0f);
}

TEST(locked_bounds_cannot_be_disabled) {
    LockedProbe b;
    CHECK_THROWS_AS(b.DisableUpperBound(), std::invalid_argument);
    CHECK_THROWS_AS(b.DisableLowerBound(), std::invalid_argument);
    CHECK_THROWS_AS(b.SetUpperBoundEnabled(false), std::invalid_argument);
    CHECK_THROWS_AS(b.SetLowerBoundEnabled(false), std::invalid_argument);
    CHECK(b.IsUpperBoundEnabled());
    CHECK(b.IsLowerBoundEnabled());
}

TEST(locked_bounds_can_still_be_enabled_and_moved) {
    LockedProbe b;
    b.EnableUpperBound();
    b.SetLowerBoundEnabled(true);
    b.SetUpperBound(20.0f);
    b.SetLowerBound(10.0f);
    CHECK_EQ(b.GetUpperBound(), 20.0f);
    CHECK_EQ(b.GetLowerBound(), 10.0f);
    b.SetValue(0.0f);
    CHECK_EQ(b.GetValue(), 10.0f);
}

TEST(locked_bounds_error_names_the_widget) {
    LockedProbe b;
    b.SetID("locked");
    std::string message;
    try { b.DisableUpperBound(); } catch (const std::invalid_argument& e) { message = e.what(); }
    CHECK_EQ(message, std::string("In LockedProbe locked: upper bound can't be disabled."));
}

// =====================================================================
// NumberFormat
// =====================================================================

TEST(number_format_defaults) {
    fx::NumberFormat f;
    CHECK_EQ(f.GetPrecision(), 2);
    CHECK(f.GetTrailingZeros() == Z::TRIM_WHOLE);
}

TEST(number_format_precision_range) {
    CHECK_THROWS_AS(fx::NumberFormat(-1), std::out_of_range);
    CHECK_THROWS_AS(fx::NumberFormat(10), std::out_of_range);
    fx::NumberFormat zero(0);
    fx::NumberFormat nine(9);
    CHECK_EQ(zero.GetPrecision(), 0);
    CHECK_EQ(nine.GetPrecision(), 9);

    fx::NumberFormat f(3);
    CHECK_THROWS_AS(f.SetPrecision(10), std::out_of_range);
    CHECK_EQ(f.GetPrecision(), 3);                         // untouched by the throw
    CHECK_THROWS_AS(fx::NumberFormat::Format(1.0f, -1, Z::KEEP), std::out_of_range);
}

TEST(number_format_trailing_zero_modes) {
    CHECK_EQ(Fmt(3.0f, 2, Z::KEEP), std::string("3.00"));
    CHECK_EQ(Fmt(3.0f, 2, Z::TRIM_WHOLE), std::string("3"));
    CHECK_EQ(Fmt(3.0f, 2, Z::TRIM), std::string("3"));

    CHECK_EQ(Fmt(2.5f, 2, Z::KEEP), std::string("2.50"));
    CHECK_EQ(Fmt(2.5f, 2, Z::TRIM_WHOLE), std::string("2.50"));
    CHECK_EQ(Fmt(2.5f, 2, Z::TRIM), std::string("2.5"));
}

TEST(number_format_trimming_keeps_zeros_before_the_point) {
    CHECK_EQ(Fmt(100.0f, 2, Z::TRIM), std::string("100"));
    CHECK_EQ(Fmt(100.0f, 2, Z::TRIM_WHOLE), std::string("100"));
    CHECK_EQ(Fmt(10.5f, 2, Z::TRIM), std::string("10.5"));
    CHECK_EQ(Fmt(0.1f, 2, Z::TRIM), std::string("0.1"));
    CHECK_EQ(Fmt(1000000.0f, 2, Z::TRIM), std::string("1000000"));
}

TEST(number_format_rounds_to_the_precision) {
    CHECK_EQ(Fmt(1.234f, 2, Z::KEEP), std::string("1.23"));
    CHECK_EQ(Fmt(1.999f, 2, Z::KEEP), std::string("2.00"));
    CHECK_EQ(Fmt(1.999f, 2, Z::TRIM_WHOLE), std::string("2"));     // rounds, then trims
    CHECK_EQ(Fmt(-2.5f, 2, Z::TRIM), std::string("-2.5"));
}

TEST(number_format_precision_zero) {
    CHECK_EQ(Fmt(3.0f, 0, Z::KEEP), std::string("3"));
    CHECK_EQ(Fmt(3.6f, 0, Z::KEEP), std::string("4"));
    // to_chars rounds exact halves to even.
    CHECK_EQ(Fmt(2.5f, 0, Z::KEEP), std::string("2"));
    CHECK_EQ(Fmt(3.5f, 0, Z::KEEP), std::string("4"));
}

TEST(number_format_drops_the_minus_of_a_rounded_zero) {
    CHECK_EQ(Fmt(-0.001f, 2, Z::KEEP), std::string("0.00"));
    CHECK_EQ(Fmt(-0.001f, 2, Z::TRIM), std::string("0"));
    CHECK_EQ(Fmt(-0.0f, 2, Z::KEEP), std::string("0.00"));
    CHECK_EQ(Fmt(-0.4f, 0, Z::KEEP), std::string("0"));
    CHECK_EQ(Fmt(-0.006f, 2, Z::KEEP), std::string("-0.01"));      // not zero, keeps it
}

TEST(number_format_fits_the_largest_floats) {
    const std::string big = Fmt(MAX_F, 9, Z::KEEP);
    CHECK_EQ(big.size(), (size_t)49);                             // 39 digits, point, 9 decimals
    CHECK(big.rfind("340282346638528859811704183484516925440", 0) == 0);
    const std::string low = Fmt(std::numeric_limits<float>::lowest(), 9, Z::KEEP);
    CHECK_EQ(low.size(), (size_t)50);
    CHECK_EQ(low.front(), '-');
}

TEST(number_format_ignores_the_locale) {
    // Formatting never produces a decimal comma, whatever the C locale is.
    CHECK(Fmt(12.5f, 2, Z::KEEP).find(',') == std::string::npos);
}

TEST(number_format_members_use_their_settings) {
    fx::NumberFormat f(3, Z::KEEP);
    CHECK_EQ(f.Format(1.5f), std::string("1.500"));
    f.SetTrailingZeros(Z::TRIM);
    CHECK_EQ(f.Format(1.5f), std::string("1.5"));
    f.SetPrecision(0);
    CHECK_EQ(f.Format(1.6f), std::string("2"));
}

TEST(number_format_percentages) {
    fx::NumberFormat f(1);
    CHECK_EQ(f.FormatPercentage(0.425f), std::string("42.5%"));
    CHECK_EQ(f.FormatPercentage(0.42f), std::string("42%"));
    CHECK_EQ(f.FormatPercentage(1.0f), std::string("100%"));
    CHECK_EQ(f.FormatPercentage(0.0f), std::string("0%"));
    CHECK_EQ(f.FormatPercentage(-0.0001f), std::string("0%"));
}

TEST(number_format_round_trips_through_string_to_float) {
    for (float v : {0.0f, 0.5f, -2.25f, 12.75f, 1000.0f}) {
        const std::optional<float> back = fx::NumericValue::StringToFloat(Fmt(v, 2, Z::TRIM));
        CHECK(back == std::optional<float>(v));
    }
}

// =====================================================================
// NumericField
// =====================================================================

TEST(numeric_field_starts_at_zero_shown_as_text) {
    fx::NumericField f;
    CHECK_EQ(f.GetValue(), 0.0f);
    CHECK_EQ(f.GetText(), std::string("0"));
    CHECK_EQ(f.GetPromptText(), std::string("Number goes here..."));
}

TEST(numeric_field_identifies_itself) {
    fx::NumericField f;
    CHECK_EQ(f.GetFxID(), std::string("NumericField"));
    CHECK_EQ(fx::NumericField::GetClassID(), std::string("NumericField"));
}

TEST(numeric_field_construction_arms_nothing) {
    fx::NumericField f;
    CHECK(!f.HasArmedCallbacks());
}

TEST(numeric_field_set_value_updates_the_text) {
    fx::NumericField f;
    f.SetValue(12.5f);
    CHECK_EQ(f.GetText(), std::string("12.50"));                   // TRIM_WHOLE keeps 2.50-style zeros
    f.SetValue(3.0f);
    CHECK_EQ(f.GetText(), std::string("3"));
}

TEST(numeric_field_stores_what_it_shows) {
    fx::NumericField f;
    f.SetValue(1.239f);
    CHECK_EQ(f.GetText(), std::string("1.24"));
    CHECK_EQ(f.GetValue(), 1.24f);
    f.numberFormat.SetPrecision(0);
    f.SetValue(2.6f);
    CHECK_EQ(f.GetText(), std::string("3"));
    CHECK_EQ(f.GetValue(), 3.0f);
}

TEST(numeric_field_rounds_typed_text_on_defocus) {
    fx::NumericField f;
    f.numberFormat.SetPrecision(1);
    Type(f, "2.49");
    f.Defocus();
    CHECK_EQ(f.GetValue(), 2.5f);
    CHECK_EQ(f.GetText(), std::string("2.5"));
}

TEST(numeric_field_rounding_can_step_past_an_off_grid_bound) {
    // Documented edge: bounds apply before rounding, so a bound that isn't
    // on the precision's grid can be overshot by the rounding.
    fx::NumericField f;
    {
        CerrCapture quiet;
        f.SetUpperBound(9.996f);
    }
    f.SetValue(20.0f);
    CHECK_EQ(f.GetValue(), 10.0f);
}

TEST(numeric_field_set_value_clamps) {
    fx::NumericField f;
    f.SetUpperBound(10.0f);
    f.SetLowerBound(-10.0f);
    f.SetValue(15.0f);
    CHECK_EQ(f.GetValue(), 10.0f);
    CHECK_EQ(f.GetText(), std::string("10"));
    f.SetValue(-15.0f);
    CHECK_EQ(f.GetValue(), -10.0f);
}

TEST(numeric_field_set_value_rejects_nan_and_keeps_everything) {
    fx::NumericField f;
    f.SetValue(4.0f);
    CHECK_THROWS_AS(f.SetValue(NAN_F), std::invalid_argument);
    CHECK_THROWS_AS(f.SetValue(INF_F), std::invalid_argument);
    CHECK_EQ(f.GetValue(), 4.0f);
    CHECK_EQ(f.GetText(), std::string("4"));
}

TEST(numeric_field_safe_set_keeps_the_text_in_step) {
    fx::NumericField f;
    CHECK(f.SetValueSafe(6.0f));
    CHECK_EQ(f.GetText(), std::string("6"));                       // went through the override
    CHECK(!f.SetValueSafe(NAN_F));
    CHECK_EQ(f.GetText(), std::string("6"));
}

TEST(numeric_field_set_text_reads_the_number) {
    fx::NumericField f;
    f.SetText("42");
    CHECK_EQ(f.GetValue(), 42.0f);
    CHECK_EQ(f.GetText(), std::string("42"));
    f.SetText("05");
    CHECK_EQ(f.GetValue(), 5.0f);
    CHECK_EQ(f.GetText(), std::string("5"));                       // shown again with the format
}

TEST(numeric_field_set_text_clamps) {
    fx::NumericField f;
    f.SetUpperBound(10.0f);
    f.SetText("50");
    CHECK_EQ(f.GetValue(), 10.0f);
    CHECK_EQ(f.GetText(), std::string("10"));
}

TEST(numeric_field_set_text_with_junk_warns_and_keeps_the_value) {
    FieldProbe f;
    f.SetID("field");
    f.SetValue(7.0f);
    CerrCapture cerr;
    f.SetText("abc");
    CHECK_EQ(f.GetValue(), 7.0f);
    CHECK_EQ(f.GetText(), std::string("7"));
#ifndef NDEBUG                                            // CPPFX_WARN is gone in Release
    CHECK(cerr.Contains("NumericField field"));
    CHECK(cerr.Contains("invalid text"));
#endif
}

TEST(numeric_field_set_text_does_not_arm_invalid_input) {
    // onInvalidInput is about the user's typing, not the program's mistakes.
    fx::NumericField f;
    Watch(f.onInvalidInput);
    CerrCapture quiet;
    f.SetText("abc");
    CHECK(!f.onInvalidInput.IsArmed());
}

TEST(numeric_field_set_text_cannot_empty_it) {
    // Empty text isn't a number, so SetText("") warns and refills the field.
    // ClearText is the way to show the prompt.
    fx::NumericField f;
    f.SetValue(3.0f);
    CerrCapture quiet;
    f.SetText("");
    CHECK_EQ(f.GetText(), std::string("3"));
}

TEST(numeric_field_clear_text_shows_the_prompt_and_keeps_the_value) {
    fx::NumericField f;
    f.SetValue(3.0f);
    f.ClearText();
    CHECK(f.IsTextEmpty());
    CHECK_EQ(f.GetValue(), 3.0f);
}

TEST(numeric_field_follows_its_format) {
    fx::NumericField f;
    f.numberFormat.SetTrailingZeros(Z::KEEP);
    f.SetValue(3.0f);
    CHECK_EQ(f.GetText(), std::string("3.00"));
    f.numberFormat.SetPrecision(0);
    f.SetValue(2.4f);
    CHECK_EQ(f.GetText(), std::string("2"));
}

// --- Defocus ---------------------------------------------------------

TEST(numeric_field_defocus_reads_typed_text) {
    fx::NumericField f;
    Type(f, "75");
    f.Defocus();
    CHECK(!f.IsFocused());
    CHECK_EQ(f.GetValue(), 75.0f);
    CHECK_EQ(f.GetText(), std::string("75"));
}

TEST(numeric_field_defocus_reformats_typed_text) {
    fx::NumericField f;
    Type(f, "007.50");
    f.Defocus();
    CHECK_EQ(f.GetValue(), 7.5f);
    CHECK_EQ(f.GetText(), std::string("7.50"));
}

TEST(numeric_field_defocus_clamps) {
    fx::NumericField f;
    f.SetLowerBound(0.0f);
    f.SetUpperBound(10.0f);
    Type(f, "50");
    f.Defocus();
    CHECK_EQ(f.GetValue(), 10.0f);
    Type(f, "-3");
    f.Defocus();
    CHECK_EQ(f.GetValue(), 0.0f);
}

TEST(numeric_field_defocus_with_junk_reverts_and_reports) {
    fx::NumericField f;
    Watch(f.onInvalidInput);
    f.SetValue(4.0f);
    Type(f, "12a");
    f.Defocus();
    CHECK_EQ(f.GetValue(), 4.0f);
    CHECK_EQ(f.GetText(), std::string("4"));
    CHECK(f.onInvalidInput.IsArmed());
}

TEST(numeric_field_defocus_with_overflow_reports) {
    fx::NumericField f;
    Watch(f.onInvalidInput);
    Type(f, "1e39");
    f.Defocus();
    CHECK_EQ(f.GetValue(), 0.0f);
    CHECK(f.onInvalidInput.IsArmed());
}

TEST(numeric_field_defocus_with_empty_text_does_nothing) {
    fx::NumericField f;
    Watch(f.onInvalidInput);
    Watch(f.onChange);
    f.SetValue(4.0f);
    f.onChange.Disarm();
    Type(f, "");
    f.onChange.Disarm();                                   // typing artefact, see the file comment
    f.Defocus();
    CHECK(f.IsTextEmpty());                                // the prompt stays
    CHECK_EQ(f.GetValue(), 4.0f);
    CHECK(!f.onInvalidInput.IsArmed());
    CHECK(!f.onChange.IsArmed());
}

TEST(numeric_field_defocus_arms_on_change_only_for_a_new_value) {
    fx::NumericField f;
    Watch(f.onChange);
    f.SetValue(5.0f);
    f.onChange.Disarm();

    Type(f, "5.0");                                        // same number, different text
    f.onChange.Disarm();
    f.Defocus();
    CHECK(!f.onChange.IsArmed());
    CHECK_EQ(f.GetText(), std::string("5"));

    Type(f, "6");
    f.onChange.Disarm();
    f.Defocus();
    CHECK(f.onChange.IsArmed());
}

TEST(numeric_field_programmatic_value_survives_focus) {
    // SetValue from code while unfocused, then the user clicks in and out.
    fx::NumericField f;
    f.SetValue(7.0f);
    f.Focus();
    f.Defocus();
    CHECK_EQ(f.GetValue(), 7.0f);
}

TEST(numeric_field_focus_round_trip_changes_nothing) {
    // Clicking in and out without typing must not change the value or arm onChange.
    fx::NumericField f;
    Watch(f.onChange);
    f.SetValue(1.239f);
    const float before = f.GetValue();
    f.onChange.Disarm();
    f.Focus();
    f.Defocus();
    CHECK_EQ(f.GetValue(), before);
    CHECK(!f.onChange.IsArmed());
}

TEST(numeric_field_focus_round_trip_at_precision_zero) {
    fx::NumericField f;
    Watch(f.onChange);
    f.numberFormat.SetPrecision(0);
    f.SetValue(2.5f);
    const float before = f.GetValue();
    f.onChange.Disarm();
    f.Focus();
    f.Defocus();
    CHECK_EQ(f.GetValue(), before);
    CHECK(!f.onChange.IsArmed());
}

TEST(numeric_field_focus_round_trip_at_full_precision) {
    // At precision 9 the text is long; reading it back must still land on the same float.
    fx::NumericField f;
    f.numberFormat.SetPrecision(9);
    for (float v : {0.1f, 1.239f, -2.71828f, 1234.5678f}) {
        f.SetValue(v);
        const float before = f.GetValue();
        f.Focus();
        f.Defocus();
        CHECK_EQ(f.GetValue(), before);
    }
}

// --- onChange through SetValue ---------------------------------------

TEST(numeric_field_set_value_arms_on_change_for_new_values_only) {
    fx::NumericField f;
    Watch(f.onChange);
    f.SetValue(5.0f);
    CHECK(f.onChange.IsArmed());
    f.onChange.Disarm();
    f.SetValue(5.0f);
    CHECK(!f.onChange.IsArmed());
}

TEST(numeric_field_reformatting_alone_does_not_arm_on_change) {
    fx::NumericField f;
    Watch(f.onChange);
    f.SetValue(5.0f);
    f.onChange.Disarm();
    f.numberFormat.SetTrailingZeros(Z::KEEP);
    f.SetValue(5.0f);                                      // text "5" -> "5.00", value the same
    CHECK_EQ(f.GetText(), std::string("5.00"));
    CHECK(!f.onChange.IsArmed());
}

TEST(numeric_field_clamped_to_the_same_value_does_not_arm) {
    fx::NumericField f;
    Watch(f.onChange);
    f.SetUpperBound(10.0f);
    f.SetValue(10.0f);
    f.onChange.Disarm();
    f.SetValue(50.0f);                                     // clamps back to 10
    CHECK(!f.onChange.IsArmed());
}

TEST(numeric_field_keeps_an_earlier_arm) {
    // A change made earlier in the frame must survive a no-op set.
    fx::NumericField f;
    Watch(f.onChange);
    f.SetValue(5.0f);
    CHECK(f.onChange.IsArmed());
    f.SetValue(5.0f);
    CHECK(f.onChange.IsArmed());
}

TEST(numeric_field_focus_action_without_input_arms_nothing) {
    fx::NumericField f;
    Watch(f.onChange);
    f.Focus();
    f.DoFocusAction(0.0f);
    CHECK(!f.onChange.IsArmed());
}

TEST(numeric_field_focus_action_keeps_an_earlier_arm) {
    fx::NumericField f;
    Watch(f.onChange);
    f.SetValue(5.0f);
    f.Focus();
    f.DoFocusAction(0.0f);
    CHECK(f.onChange.IsArmed());
}

// --- callbacks -------------------------------------------------------

TEST(numeric_field_lists_on_invalid_input) {
    fx::NumericField f;
    int calls = 0;
    f.onInvalidInput.Set([&calls] { ++calls; });
    f.onInvalidInput.Arm();
    CHECK(f.HasArmedCallbacks());
    f.DoCallbacks();
    CHECK_EQ(calls, 1);

    f.onInvalidInput.Arm();
    f.DisarmCallbacks();
    CHECK(!f.onInvalidInput.IsArmed());
}

TEST(numeric_field_still_lists_on_submit) {
    fx::NumericField f;
    Watch(f.onSubmit);
    f.onSubmit.Arm();
    CHECK(f.HasArmedCallbacks());
}

// --- bounds after the fact -------------------------------------------

TEST(numeric_field_new_bounds_apply_after_clamp) {
    // Bounds apply to the next set, or to the current value through Clamp.
    fx::NumericField f;
    f.SetValue(50.0f);
    f.SetUpperBound(10.0f);
    CHECK_EQ(f.GetValue(), 50.0f);
    f.Clamp();
    CHECK_EQ(f.GetValue(), 10.0f);
    CHECK_EQ(f.GetText(), std::string("10"));              // through the override, so the text follows
}

// --- GUI -------------------------------------------------------------

TEST(numeric_field_can_be_added_to_the_gui) {
    fx::GUI gui;
    fx::NumericField* a = gui.AddItem<fx::NumericField>();
    fx::NumericField* b = gui.AddItem<fx::NumericField>("mine");
    CHECK(a != nullptr);
    CHECK_EQ(a->GetID(), std::string("GUI_AUTO_NumericField_0"));
    CHECK_EQ(b->GetID(), std::string("mine"));
    CHECK(gui.GetItem<fx::NumericField>("mine") == b);
    CHECK_EQ(gui.GetTotalItemCount("NumericField"), (size_t)2);
}
