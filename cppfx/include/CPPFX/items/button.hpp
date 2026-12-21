#ifndef CPPFX_BUTTON_H
#define CPPFX_BUTTON_H

#include <string>    // for string
#include <raylib.h>

#include "../base_item.hpp"
#include "../properties/colour.hpp"
#include "../mixins/embedded.hpp"
#include "../bases/text_item.hpp"

/**
 *  @file
 *  @brief Contains Button and EmbeddedButton.
 */

namespace CPPFX {

/**
 * @class Button
 * @brief A single click pushable item.
 * @details Shows pressedColour for a moment after a click. Has border.
 */
class Button : public TextItem {
public:
    void GetProperties(std::vector<Property*>& out) override; ///< TextItem's, plus pressedColour

    Colour pressedColour{this, "pressedColour"}; ///< colour shown right after a click

    Button() : Item("Button"), TextItem("Button") { pressedColour.SetColour(GRAY); }
    explicit Button(const std::string& id) : Item("Button"), TextItem(id) { pressedColour.SetColour(GRAY); }

    void DrawMyself() const override;
    void DoFocusAction(float dt) override;

    void Defocus() override;

    /**
     *  @brief Sets how long pressedColour is shown after a click.
     *  @param time in seconds, default 0.1
     *  @throws std::invalid_argument if time is negative, NaN or infinite
     */
    void SetPressedTime(float time);
    float GetPressedTime() const;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

protected:
    float pressedTime = 0.1f; ///< in seconds
};

/**
 *  @class EmbeddedButton
 *  @brief Button used as a part of composite widgets.
 *  @see Embedded
 */
class EmbeddedButton : public Button, public virtual Embedded {
public:
    friend class Spinner;

    void DoFocusAction(float dt) override;

protected:
    explicit EmbeddedButton(Item* owner = nullptr, const std::string& id = "") : Item("EmbeddedButton"), Embedded(owner), Button() { ID = id; }
};

}

#endif // CPPFX_BUTTON_H
