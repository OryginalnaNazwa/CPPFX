#ifndef CPPFX_PRESSED_BUTTON_H
#define CPPFX_PRESSED_BUTTON_H

#include <string>    // for string
#include <raylib.h>

#include "../base_item.hpp"
#include "../mixins/persistent_state.hpp"
#include "../bases/text_item.hpp"

/**
 *  @file
 *  @brief Contains PressedButton.
 */

namespace CPPFX {

/**
 *  @class PressedButton
 *  @brief Button that stays pressed until clicked again.
 *  @details Shows pressedText and pressedColour while pressed. Has border.
 */
class PressedButton : public TextItem, public virtual PersistentState {
public:
    void GetProperties(std::vector<Property*>& out) override; ///< TextItem's, plus pressedColour


    PressedButton() : Item("PressedButton"), TextItem("PressedButton") {}

    void DrawMyself() const override;
    void DoFocusAction(float dt) override; ///< does nothing
    void DoFocusAction(float dt, Vector2 mousePosition) override; ///< switches the press

    /**
     *  @brief Sets the text shown while pressed.
     *  @param value new text
     */
    void SetPressedText(const std::string& value);
    void ClearPressedText(); ///< empties the text shown while pressed
    const std::string& GetPressedText() const; ///< text shown while pressed

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

private:
    std::string pressedText = "Pressed Button"; ///< text shown while pressed
};

}

#endif // CPPFX_PRESSED_BUTTON_H
