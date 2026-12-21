#ifndef CPPFX_PERSISTENT_STATE_H
#define CPPFX_PERSISTENT_STATE_H

#include <string>    // for string
#include <raylib.h>

#include "../base_item.hpp"
#include "../properties/colour.hpp"

/**
 *  @file
 *  @brief Contains PersistentState.
 */

namespace CPPFX {

/**
 *  @class PersistentState
 *  @brief Used for widgets with persistent state, ones that remember whether they have been clicked, for example.
 */
class PersistentState : public virtual Item {
public:
    Colour pressedColour{this, "pressedColour"}; ///< colour while pressed

    /**
     *  @brief Sets whether the item is pressed.
     *  @details Calls onChange if the press value changed.
     *  @param flag true - pressed
     */
    void SetPressed(bool flag);
    /**
     *  @brief Sets pressed to true.
     *  @details Calls onChange if the press value changed.
     */
    void Press();
    /**
     *  @brief Sets pressed to false.
     *  @details Calls onChange if the press value changed.
     */
    void Unpress();
    /**
     *  @brief Toggles pressed.
     *  @details Calls onChange.
     */
    void SwitchPress();
    /**
     *  @brief Checks whether the item is pressed.
     *  @returns true if yes.
     */
    bool IsPressed() const;

protected:
    /**
     *  @brief Sets pressed colour to GRAY (as darker default colour)
     */
    PersistentState() : Item(), pressed(false) { pressedColour.SetColour(GRAY); }
    PersistentState(const std::string& id, float w, float h) : Item(id, w, h), pressed(false) { pressedColour.SetColour(GRAY); }
    ~PersistentState() = default;

    bool pressed; ///< whether the item is pressed.
};

}

#endif // CPPFX_PERSISTENT_STATE_H
