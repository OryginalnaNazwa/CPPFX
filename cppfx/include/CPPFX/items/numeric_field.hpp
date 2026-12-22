#ifndef CPPFX_NUMERIC_FIELD_H
#define CPPFX_NUMERIC_FIELD_H

#include <string>  // for string
#include <vector>  // for vector

#include "../base_item.hpp"
#include "../properties/callback.hpp"
#include "../mixins/embedded.hpp"
#include "../mixins/numeric_bounds.hpp"
#include "text_field.hpp"

/**
 *  @file
 *  @brief Contains NumericField and EmbeddedNumericField.
 */

namespace CPPFX {

/**
 *  @class NumericField
 *  @brief Text field for entering numbers.
 *  @details Holds a numeric value with optional bounds. The text is read when the field
 *           loses focus, the submit key included: clamped to the enabled bounds, then shown
 *           again with numberFormat. Unreadable text goes back to the previous value.
 *           Empty text stays empty and shows the prompt, the value doesn't change.
 */
class NumericField : public TextField, public virtual NumericBounds {
public:
    void GetProperties(std::vector<Property*>& out) override; ///< TextField's, plus numberFormat


    /**
     *  @brief Starts at 0, shown as text.
     */
    NumericField() : Item("NumericField") { SetValue(value); SetPromptText("Number goes here..."); }

    Callback onInvalidInput{this, "onInvalidInput"}; ///< Launches when the field loses focus with text that isn't a number

    /**
     *  @brief Handles text input.
     *  @details As in TextField, but keystrokes don't call onChange - the value
     *           only changes when the text is read.
     *  @see TextField::DoFocusAction
     */
    void DoFocusAction(float dt) override;

    /**
     *  @brief Reads the text into the value.
     *  @details Calls onChange if the value changed, onInvalidInput if the text isn't a number.
     *           Does nothing with empty text.
     */
    void Defocus() override;

    /**
     *  @brief Sets the value and shows it as text.
     *  @details Clamps to the enabled bounds, then rounds to numberFormat's precision, so the
     *           value is always what the field shows. Calls onChange only if the value changed.
     *  @param value new value
     *  @throws std::invalid_argument if the value is NaN or infinite
     */
    void SetValue(float value) override;
    /**
     *  @brief Sets the value from text.
     *  @details The text is read and shown again with numberFormat, so "05" becomes "5".
     *           Empty text isn't a number either - use ClearText to show the prompt.
     *  @param text new text, a number
     *  @note Prints a warning if the text isn't a number, and keeps the previous value.
     */
    void SetText(const std::string& text) override;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

protected:
    /**
     *  @see Item::GetCallbacks
     *  @details Adds onInvalidInput.
     */
    void GetCallbacks(std::vector<Callback*>& out) override;
};

/**
 *  @class EmbeddedNumericField
 *  @brief NumericField used as a part of composite widgets.
 *  @details numberFormat, the bounds and the value setters are hidden - the composite keeps them in step with its own.
 *  @see Embedded
 */
class EmbeddedNumericField : public NumericField, public virtual Embedded {
public:
    friend class EditableSpinner;

    void DoFocusAction(float dt) override; ///< only when focused

protected:
    /**
     *  @param owner composite this widget is part of
     *  @param id name of this part, used in error messages
     */
    explicit EmbeddedNumericField(Item* owner = nullptr, const std::string& id = "") : Item("EmbeddedNumericField"), Embedded(owner) { ID = id; DoNotExpandToTextAutomatically(); }

    using NumericField::numberFormat;
    using NumericField::SetValue;
    using NumericField::SetValueSafe;
    using NumericField::SetValueFromString;
    using NumericField::SetText;
    using NumericField::SetUpperBound;
    using NumericField::SetLowerBound;
    using NumericField::EnableUpperBound;
    using NumericField::DisableUpperBound;
    using NumericField::SetUpperBoundEnabled;
    using NumericField::EnableLowerBound;
    using NumericField::DisableLowerBound;
    using NumericField::SetLowerBoundEnabled;
    using NumericField::Clamp;
};

}

#endif // CPPFX_NUMERIC_FIELD_H
