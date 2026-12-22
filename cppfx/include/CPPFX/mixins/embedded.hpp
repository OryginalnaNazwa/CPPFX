#ifndef CPPFX_EMBEDDED_H
#define CPPFX_EMBEDDED_H

#include <cstddef>   // for size_t
#include <string>    // for string
#include <raylib.h>

#include "../base_item.hpp"

/**
 *  @file
 *  @brief Contains Embedded.
 */

namespace CPPFX {

/**
 *  @class Embedded
 *  @brief For embedded widgets forming composite widgets.
 *  @details Hides unsafe Item methods as protected. The overrides only forward to Item -
 *           they exist to restrict access. Uses friends to limit boilerplate in the
 *           composites using the restricted methods.
 *  @note Doesn't hide them fully, a C++ limitation: they can still be called with the
 *        Item:: prefix, or through an Item pointer or reference, since access is checked
 *        against the static type. It stops accidental misuse and that's important.
 */
class Embedded : public virtual Item {
public:
    friend class Spinner;
    friend class EditableSpinner;
    friend class Button;
    friend class ComboBox;
    friend class SearchableDropDown;
    friend class RadioGroup;

    /**
     *  @see Item::DoFocusAction
     *  @note Embedded subclasses should check their own focus, since it's not controlled by GUI.
     */
    void DoFocusAction(float dt) override = 0;
    /*  Do this in subclasses:
        void DoFocusAction(float dt) {
            if (IsFocused()) SUBCLASS::DoFocusAction(dt);
        }
    */

protected:

    /**
     *  @brief Constructor for embedded versions of widgets.
     *  @param owner composite this widget is part of
     */
    explicit Embedded(Item* owner = nullptr) : owner(owner) {}
    ~Embedded() = default;

    Item* owner; ///< composite this widget is part of

    std::string Describe() const override; ///< "ownerFxID ownerID in fxID ID"

    // hidden from users, only forward to Item
    void SetX(float x) override { Item::SetX(x); }
    void SetY(float y) override { Item::SetY(y); }
    void SetXY(float x, float y) override { Item::SetXY(x, y); }
    void SetXY(Vector2 xy) override { Item::SetXY(xy); }
    void SetXY(float xy) override { Item::SetXY(xy); }
    void SetHeight(float value) override { Item::SetHeight(value); }
    void SetWidth(float value) override { Item::SetWidth(value); }
    void SetDimensions(float width, float height) override { Item::SetDimensions(width, height); }
    void SetDimensions(Vector2 dimensions) override { Item::SetDimensions(dimensions); }
    void SetDimensions(float value) override { Item::SetDimensions(value); }
    void SetToScreen() override { Item::SetToScreen(); }
    void SetToWorld() override { Item::SetToWorld(); }
    void ConsumeClicks() override { Item::ConsumeClicks(); }
    void LetClicksThrough() override { Item::LetClicksThrough(); }
    bool DoesEatClicks() const { return Item::DoesEatClicks(); } ///< as in Item
    const std::string& GetID() const override { return Item::GetID(); }
    void SetPriority(int value) override { Item::SetPriority(value); }
    void MoveUpPriority() override { Item::MoveUpPriority(); }
    void MoveDownPriority() override { Item::MoveDownPriority(); }
    size_t GetPriority() const { return Item::GetPriority(); } ///< as in Item
};

inline std::string Embedded::Describe() const {
    return owner ? owner->Describe() + " in " + Item::Describe() : Item::Describe();
}

}

#endif // CPPFX_EMBEDDED_H
