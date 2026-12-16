#include "harness.hpp"

#include <CPPFX/items.hpp>

#include <limits>
#include <stdexcept>

/**********************************************************************
 *  @file test_animation_times.cpp
 *  @brief Setters of the caret's blink times and the button's pressed time.
 **********************************************************************/

namespace fx = CPPFX;

namespace {

constexpr float NOT_A_NUMBER = std::numeric_limits<float>::quiet_NaN();
constexpr float INFINITE = std::numeric_limits<float>::infinity();

}

TEST(text_field_caret_times_store_valid_values) {
    fx::TextField field;
    CHECK_NEAR(field.GetCaretShownTime(), 0.5f, 1e-6);
    CHECK_NEAR(field.GetCaretHiddenTime(), 0.5f, 1e-6);
    field.SetCaretShownTime(0.15f);
    CHECK_NEAR(field.GetCaretShownTime(), 0.15f, 1e-6);
    field.SetCaretHiddenTime(0.0f);   // no blinking
    CHECK_NEAR(field.GetCaretHiddenTime(), 0.0f, 1e-6);
}

TEST(text_field_caret_times_reject_bad_values) {
    fx::TextField field;
    for (const float bad : {-0.1f, NOT_A_NUMBER, INFINITE}) {
        CHECK_THROWS_AS(field.SetCaretShownTime(bad), std::invalid_argument);
        CHECK_THROWS_AS(field.SetCaretHiddenTime(bad), std::invalid_argument);
    }
    CHECK_THROWS_AS(field.SetCaretShownTime(0.0f), std::invalid_argument);
    CHECK_NEAR(field.GetCaretShownTime(), 0.5f, 1e-6);    // unchanged
    CHECK_NEAR(field.GetCaretHiddenTime(), 0.5f, 1e-6);
}

TEST(button_pressed_time_stores_valid_values) {
    fx::Button button;
    CHECK_NEAR(button.GetPressedTime(), 0.1f, 1e-6);
    button.SetPressedTime(0.0f);
    CHECK_NEAR(button.GetPressedTime(), 0.0f, 1e-6);
    button.SetPressedTime(0.3f);
    CHECK_NEAR(button.GetPressedTime(), 0.3f, 1e-6);
}

TEST(button_pressed_time_rejects_bad_values) {
    fx::Button button;
    for (const float bad : {-0.1f, NOT_A_NUMBER, INFINITE}) {
        CHECK_THROWS_AS(button.SetPressedTime(bad), std::invalid_argument);
    }
    CHECK_NEAR(button.GetPressedTime(), 0.1f, 1e-6);      // unchanged
}
