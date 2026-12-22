#ifndef CPPFX_EDITABLE_SPINNER_H
#define CPPFX_EDITABLE_SPINNER_H

#include <string>    // for string
#include <vector>    // for vector
#include <raylib.h>

#include "../base_item.hpp"
#include "../properties/callback.hpp"
#include "numeric_field.hpp"
#include "spinner.hpp"

/**
 *  @file
 *  @brief Contains EditableSpinner.
 */

namespace CPPFX {

/**
 *  @class EditableSpinner
 *  @brief Spinner in which you can enter a value.
 *  @details Composed of a Spinner and a NumericField. The text is read when the field loses focus or is
 *           submitted, and before a button press, so typing 5 and pressing up gives 6. Text that isn't
 *           a number keeps the previous value and arms editArea.onInvalidInput.
 *           editArea keeps the spinner's value, bounds, numberFormat, showBorder, colour, font and value margin - set them on the spinner.
 */
class EditableSpinner : virtual public Item, public Spinner {
public:
    void GetParts(std::vector<Item*>& out) override; ///< Spinner's, plus editArea

    EmbeddedNumericField editArea{this, "editArea"}; ///< shows the value and lets you type a new one

    EditableSpinner() : Item("EditableSpinner"), Spinner("EditableSpinner") {
        editArea.SetX(xAnchor);
        editArea.SetY(yAnchor);
        editArea.SetWidth(width - incrementButton.GetWidth());
        editArea.SetHeight(height);
        editArea.border.SetThickness(2.0f);
        editArea.font.SetFontSize(font.GetFontSize());
        SyncEditArea();
        editArea.SetValue(value);
    }

    /**
     *  @see Item::GetCallbacks
     *  @details Adds editArea's onHover, onDehover, onSubmit and onInvalidInput.
     */
    void GetCallbacks(std::vector<Callback*>& out) override;

    void DrawMyself() const override;
    /**
     *  @brief Copies the spinner's settings into editArea.
     *  @details When numberFormat has changed, the value is set again, so it's rounded to the new precision. Not while typing.
     *  @see SyncEditArea
     */
    void DoPassiveAction(float dt) override;
    /**
     *  @brief Updates the buttons and editArea, and takes its value once it's submitted.
     */
    void DoFocusAction(float dt) override;
    /**
     *  @brief Focuses the clicked part. Clicking outside editArea reads its text.
     */
    void DoFocusAction(float dt, Vector2 mousePosition) override;
    /**
     *  @brief Defocuses and reads the text, if it was being edited.
     */
    void Defocus() override;

    void SetToScreen() override;
    void SetToWorld() override;

    /**
     *  @see Spinner::SetX
     *  @details Moves editArea.
     */
    void SetX(float x) override;
    /**
     *  @see Spinner::SetY
     *  @details Moves editArea.
     */
    void SetY(float y) override;
    /**
     *  @see Spinner::SetWidth
     *  @details Changes the width of the text field.
     */
    void SetWidth(float value) override;
    /**
     *  @see Spinner::SetHeight
     *  @details Changes the height of the text field.
     */
    void SetHeight(float value) override;
    /**
     *  @see Spinner::SetValue
     *  @details Puts the value into the text field.
     */
    void SetValue(float value) override;

    /**
     *  @see Spinner::SetValueMargin
     *  @details Sets editArea's text margin.
     */
    void SetValueMargin(float margin) override;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

private:
    void SyncEditArea(); ///< copies bounds, numberFormat, showBorder, colour, font and value margin into editArea, without warnings. Not the value - SetValue does that
    void CommitEditArea(); ///< if editArea is being edited, defocuses it and takes its value
};

}

#endif // CPPFX_EDITABLE_SPINNER_H
