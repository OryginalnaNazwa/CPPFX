#ifndef ITEM_H
#define ITEM_H

/**
 *  @file
 *  @brief Item, the abstract base of every widget.
 *  @details Holds what all widgets share: position, size, colour, border,
 *           visibility, activity, focus, priority and the click/hover callbacks.
 *           Included through CPPFX.hpp.
 */

#include "properties.hpp"
#include <cstddef>       // for size_t
#include <functional>    // for function
#include <string>        // for string
#include <raylib.h>      // for Vector2

namespace CPPFX {

class GUI;

/**
 *  @class Item
 *  @brief Abstract base of every widget.
 */
class Item {
    friend class GUI;
    friend class Property; // for Describe, in properties' error messages
    friend class Embedded; // for Describe, in embedded parts' error messages
public:
    Colour colour{this, "colour"}; ///< primary colour
    Colour hoveredColour{this, "hoveredColour"}; ///< you can also use it for other things, it's legal!
    Border border{this, "border"}; ///< all but a few items have it.

    /**
     *  @brief Launches on click.
     */
    Callback onClick{this, "onClick"};
    /**
     *  @brief Launches when x,y coordinates were changed
     */
    Callback onMove{this, "onMove"};
    /**
     *  @brief Launches when value was changed
     *  @details What value means depends on widget.
     */
    Callback onChange{this, "onChange"};
    /**
     *  @brief Launches when the widget was focused.
     *  @details Only when it was not focused before
     */
    Callback onFocus{this, "onFocus"};
    /**
     *  @brief Launches when width or height were changed
     */
    Callback onResize{this, "onResize"};
    /**
     *  @brief Launches when item is hovered.
     *  @see onDehover
     */
    Callback onHover{this, "onHover"};
    /**
     *  @brief Launches when widget stops being hovered
     *  @see onHover
     */
    Callback onDehover{this, "onDehover"};

    Item() = default; ///< for vectors and stuff, don't use normally
    /**
     *  @brief Constructor with the default size (width 200, height 100).
     *  @param i fxID of the new item.
     */
    Item(const std::string& i) : Item(i, 200.0f, 100.0f) {}
    /**
     *  @brief Constructor for items with different dimensions than the default ones.
     *  @param i fxID of the new item.
     *  @param w width
     *  @param h height
     */
    Item(const std::string& i, float w, float h) : fxID(i), height(h), width(w) {}

    Item(const Item&) = delete;
    Item& operator=(const Item&) = delete;

    virtual ~Item() = default;

    /**
     *  @brief Draws the item.
     */
    virtual void DrawMyself() const = 0;
    /**
     *  @brief Checks whether the item was clicked.
     *  @details Checks whether the mouse position is within the area of the item.
     *  @param mousePosition position of mouse during the click
     *  @returns true if was clicked.
     */
    virtual bool WasIClicked(Vector2 mousePosition) const;
    /**
     *  @brief Action done every frame.
     *  @param dt time since the last frame, in seconds
     */
    virtual void DoPassiveAction(float dt);
    /**
     *  @brief Action done on frames when the widget is hovered.
     *  @details Does nothing by default.
     *  @param dt time since the last frame, in seconds
     *  @param mousePosition cursor's position, in the item's own coordinate system (screen or world)
     */
    virtual void DoHoverAction(float dt, const Vector2 mousePosition);
    /**
     *  @brief Action done while the item is focused.
     *  @param dt time since the last frame, in seconds
     */
    virtual void DoFocusAction(float dt) = 0;
    /**
     *  @brief Action done while the item is focused and it depends on mouse click.
     *  @details Defaults to DoFocusAction(float).
     *  @param dt time since the last frame, in seconds
     *  @param mousePosition mouse's x and y during the recent click, in the item's
     *         own coordinate system (screen or world).
     */
    virtual void DoFocusAction(float dt, Vector2 mousePosition);

    /**
     *  @brief Sets focused to true.
     */
    virtual void Focus();
    /**
     *  @brief Sets focused to false.
     */
    virtual void Defocus();
    /**
     *  @brief Checks whether the item is in focus.
     *  @returns Focus state - true if focused
     */
    bool IsFocused() const;

    /**
     *  @brief Marks the item as being under the cursor.
     *  @details Called by the GUI every frame while it is. Calls onHover only when the cursor has just entered.
     */
    virtual void Hover();
    /**
     *  @brief Marks the item as not being under the cursor.
     *  @details Called by the GUI once the cursor leaves. Calls onDehover if the item was hovered.
     */
    virtual void Dehover();
    /**
     *  @brief Checks whether the item is under the cursor.
     *  @returns true if hovered
     */
    bool IsHovered() const;
    /**
     *  @brief Swaps colour with hoveredColour.
     */
    void SwapHoverColour();
    /**
     *  @brief Sets both onHover and onDehover callbacks to SwapHoverColour.
     *  @details Swaps immediately in a hovered widget. Overrides those callbacks.
     *  @see SwapHoverColour
     */
    void SetHoverCallbacksToSwap();

    /**
     *  @brief Makes the item inactive.
     */
    virtual void MakeInactive();
    /**
     *  @brief Makes the item active.
     */
    virtual void MakeActive();
    /**
     *  @brief Sets the item's activity state.
     *  @param flag true - inactive, false - active
     */
    virtual void SetInactive(bool flag);
    /**
     *  @brief Checks whether the item is inactive.
     *  @returns true if inactive
     */
    bool IsInactive() const { return inactive; }

    /**
     *  @brief Makes the item invisible.
     */
    virtual void MakeInvisible();
    /**
     *  @brief Makes the item visible.
     */
    virtual void MakeVisible();
    /**
     *  @brief Sets the item's visibility.
     *  @param flag true - visible.
     */
    virtual void SetVisible(bool flag);
    /**
     *  @brief Checks whether the item is visible.
     *  @returns true if visible.
     */
    bool IsVisible() const { return visible; }

    /**
     *  @brief Makes the item invisible and not interactable.
     *  @details Calls MakeInvisible and MakeInactive.
     *  @see Item::MakeInvisible
     *  @see Item::MakeInactive
     */
    virtual void Hide();
    /**
     *  @brief Makes the item visible and interactable.
     *  @details Calls MakeVisible and MakeActive.
     *  @see Item::MakeVisible
     *  @see Item::MakeActive
     */
    virtual void Show();

    /**
     *  @brief Sets the coordinates' system of the item to World.
     */
    virtual void SetToWorld();
    /**
     *  @brief Sets the coordinates' system of the item to Screen.
     */
    virtual void SetToScreen();
    /**
     *  @brief Checks whether the current coordinates' system of the item is Screen based.
     *  @returns true if screen based.
     */
    bool IsScreenBased() const { return screenBased; }

    /**
     *  @brief Makes the item consume clicks.
     */
    virtual void ConsumeClicks();
    /**
     *  @brief Makes the item let clicks through it and propagate.
     */
    virtual void LetClicksThrough();
    /**
     *  @brief Checks whether the item eats clicks.
     *  @returns true if eats clicks.
     */
    bool DoesEatClicks() const { return eatsClick; }

    /**
     *  @brief Sets the x coordinate of the item.
     *  @details Calls onMove if x has changed.
     *  @param x new value to be set
     */
    virtual void SetX(float x);
    /**
     *  @brief Sets the y coordinate of the item.
     *  @details Calls onMove if y has changed.
     *  @param y new value to be set
     */
    virtual void SetY(float y);
    /**
     *  @brief Sets both x and y coordinates to the same value
     *  @details Convenience wrapper over individual setters.
     *  @param xy coordinates
     *  @see SetX
     *  @see SetY
     */
    virtual void SetXY(float xy);
    /**
     *  @brief Sets both x and y coordinate of the item.
     *  @details Convenience wrapper over individual setters.
     *  @param x new value to be set of x coordinate
     *  @param y new value to be set of y coordinate
     *  @see SetX
     *  @see SetY
     */
    virtual void SetXY(float x, float y);
    /**
     *  @brief Sets both x and y coordinate of the item.
     *  @details Convenience wrapper over individual setters.
     *  @param xy pair of the new coordinates
     *  @see SetX
     *  @see SetY
     */
    virtual void SetXY(Vector2 xy);
    /**
     *  @brief Returns x coordinate of the item.
     *  @returns x coordinate
     */
    float GetX() const;
    /**
     *  @brief Returns y coordinate of the item.
     *  @returns y coordinate
     */
    float GetY() const;
    /**
     *  @brief Gets the x,y coordinates of the item.
     *  @returns pair of coordinates
     */
    Vector2 GetXY() const;

    /**
     *  @brief Sets the height of the item.
     *  @details Calls onResize if height has changed.
     *  @param value The new height.
     *  @throws std::invalid_argument If the value is negative.
     */
    virtual void SetHeight(float value);
    /**
     *  @brief Sets the width of the item.
     *  @details Calls onResize if width has changed.
     *  @param value The new width.
     *  @throws std::invalid_argument If the value is negative.
     */
    virtual void SetWidth(float value);
    /**
     *  @brief Sets both width and height of the item.
     *  @details Just calls the appropriate methods - convenience wrapper.
     *  @param width new width
     *  @param height new height
     *  @see SetWidth
     *  @see SetHeight
     */
    virtual void SetDimensions(float width, float height);
    /**
     *  @brief Sets both width and height of the item.
     *  @details Just calls the appropriate methods - convenience wrapper.
     *  @param dimensions new width and height (in this order)
     *  @see SetWidth
     *  @see SetHeight
     */
    virtual void SetDimensions(Vector2 dimensions);
    /**
     *  @brief Sets both width and height of the item to the same value.
     *  @details Just calls the appropriate methods - convenience wrapper.
     *  @param value new value of both width and height
     *  @see SetWidth
     *  @see SetHeight
     */
    virtual void SetDimensions(float value);
    /**
     *  @brief Returns height of the item.
     *  @returns height of the item
     */
    virtual float GetHeight() const;
    /**
     *  @brief Returns total height of the item, if it's different from the standard. Takes border into account.
     *  @details Sometimes items have variable total height at runtime, or the standard height is a dimension of the "main body." For interaction, use GetHeight, for drawing - GetTotalHeight.
     *  @returns runtime height
     */
    virtual float GetTotalHeight() const;
    /**
     *  @brief Returns width of the item.
     *  @returns width of the item
     */
    virtual float GetWidth() const;
    /**
     *  @brief Returns total width of the item, if it's different from the standard. Takes border into account.
     *  @details Sometimes items have variable total width at runtime, or the standard width is a dimension of the "main body." For interaction, use GetWidth, for drawing - GetTotalWidth.
     *  @returns runtime width
     */
    virtual float GetTotalWidth() const;

    /**
     *  @brief Sets the item's priority.
     *  @details Lower number means higher priority: 0 is the top. Higher-priority
     *           items are drawn later, so they appear on top, and get clicks first.
     *           Default is 3. The GUI re-sorts on its own only after its own
     *           priority methods, so call GUI::SortOrder after using this.
     *  @param value new priority
     *  @throws std::invalid_argument if value is negative
     */
    virtual void SetPriority(int value);
    /**
     *  @brief Raises the priority by one (decreases the number).
     *  @details If priority is 0, does nothing.
     *  @see SetPriority
     */
    virtual void MoveUpPriority();
    /**
     *  @brief Lowers the priority by one (increases the number).
     *  @see SetPriority
     */
    virtual void MoveDownPriority();
    /**
     *  @brief Returns priority of the item.
     *  @details Remember that larger number is lesser priority.
     *  @returns number representing priority
     */
    size_t GetPriority() const { return priority; }

    /**
     *  @brief Checks whether any callbacks are armed.
     *  @returns true if any callback is armed
     */
    bool HasArmedCallbacks();
    /**
     *  @brief Executes armed callbacks
     */
    void DoCallbacks();
    /**
     *  @brief Disarms all callbacks.
     */
    void DisarmCallbacks();

    /**
     *  @brief Gets the list of the properties in the widget.
     *  @details By default lists colour, hoveredColour and border. For derived: call base, then push their own.
     *           Not cached, since it's meant for occasional GUI-wide changes. Mixins don't override it - widgets
     *           using them push the mixin's properties themselves, so nothing is listed twice.
     *  @param out this will be the list
     */
    virtual void GetProperties(std::vector<Property*>& out);
    /**
     *  @brief Gets the list of the widgets embedded in this one.
     *  @details Empty by default. For composites: call base, then push their parts.
     *           Not cached, since parts can change at runtime (e.g. RadioGroup's buttons).
     *  @param out this will be the list
     */
    virtual void GetParts(std::vector<Item*>& out);

    /**
     *  @brief Returns the item's ID.
     *  @returns ID
     */
    virtual const std::string& GetID() const;
    /**
     *  @brief Returns the internal library identifier of the item.
     *  @details Roughly the name of the class.
     *  @returns Internal ID
     */
    const std::string& GetFxID() const;
    /**
     *  @brief Returns the internal library identifier of the item.
     *  @details The same as GetFxID, but static.
     *  @returns Internal ID
     *  @see Item::GetFxID
     *  @note Static members are inherited: every widget must define its own,
     *        or it reports its base class's name.
     */
    static std::string GetClassID();

protected:
    const std::string fxID; ///< ID for the library.
    std::string ID; ///< ID used by the user, variable.
    std::vector<Callback*> callbackCache; ///< what GetCallbacks listed last
    size_t priority = 3; ///< drawing order; @see SetPriority.

    float xAnchor = 0.0f; ///< top left x coordinate.
    float yAnchor = 0.0f; ///< top left y coordinate.
    float height = 0.0f; ///< vertical length of the item
    float width = 0.0f; ///< horizontal length of the item
    float timer = 0.0f; ///< in case a widget needs to measure out time, e.g. for animations. In seconds, advanced by the widget itself. Fully internal.

    bool focused = false; ///< whether the item is currently doing something; was it the last item clicked.
    bool visible = true; ///< invisible items are still interactable
    bool inactive = false; ///< inactive items are not interactable
    bool eatsClick = true; ///< if false, allows the click to continue under it
    bool hovered = false; ///< is widget under cursor
    bool screenBased = false; ///< if true, item stays fixed on screen and ignores the camera.
    bool fresh = true; ///< whether the item was just created
    bool callbackCacheDirty = true; ///< set it after adding or removing a callback at runtime

    /**
     *  @brief Gets the list of the callbacks in the widget
     *  @details By default lists onClick, onMove, onChange, onFocus, onResize, onHover and onDehover. For derived: call base, then push their own
     *  @param out this will be the list
     */
    virtual void GetCallbacks(std::vector<Callback*>& out);
    /**
     *  @brief Returns cached callbacks
     *  @details Gets them if dirty.
     *  @returns the item's callbacks
     *  @see GetCallbacks
     */
    const std::vector<Callback*>& Callbacks();

    /**
     *  @brief Sets item's ID.
     *  @param id new ID to be set.
     *  @throws std::invalid_argument if the id is empty.
     */
    void SetID(const std::string& id);

    /**
     *  @brief Checks whether the item was just created
     *  @returns true if yes
     */
    bool IsFresh() const;
    /**
     *  @brief Makes the widget lose its fresh status
     */
    void MakeOld();

    virtual std::string Describe() const; ///< "fxID ID", for error messages
    std::string Prefix() const; ///< "In " + Describe() + ": "
};

}

#endif // ITEM_H
