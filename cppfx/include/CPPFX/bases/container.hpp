#ifndef CPPFX_CONTAINER_H
#define CPPFX_CONTAINER_H

#include <string>         // for string
#include <unordered_map>  // for unordered_map
#include <vector>         // for vector
#include <raylib.h>

#include "../base_item.hpp"
#include "../properties/alignment.hpp"

/**
 *  @file
 *  @brief Contains Container.
 */

namespace CPPFX {

/**
 * @class Container
 * @brief Base for layout containers.
 * @details Has border. Has alignment. Has colour - blank by default. Containers have default priority of 10 (makes sure they're under most items so they don't interfere).
 * @note Containers mostly just set X and Ys of their children.
 */
class Container : public virtual Item {
public:
    Alignment alignment{this, "alignment"}; ///< where the children are placed, TOP_LEFT by default. Only VBox and HBox use it

    virtual void DrawMyself() const override; ///< draws background and border
    virtual void DoPassiveAction(float dt) override; ///< rearranges children if flagged
    virtual void DoFocusAction(float dt) override; ///< defocuses itself

    /**
     *  @brief Adds item to the container.
     *  @details Doesn't take ownership - the item stays owned by GUI.
     *  @param item pointer to the item to be added
     *  @throws std::invalid_argument if the pointer is null or an item with the same ID is already in the container
     */
    void AddItem(Item* item);

    /**
     *  @brief Removes an item from the container.
     *  @details Doesn't destroy the item.
     *  @param ID ID of the item to be removed
     *  @throws std::out_of_range if the ID is not in the container
     */
    void RemoveItem(const std::string& ID);
    /**
     *  @brief Removes an item from the container.
     *  @details Doesn't destroy the item.
     *  @param item pointer to the item to be removed
     *  @throws std::invalid_argument if the pointer is null
     *  @throws std::out_of_range if the item is not in the container.
     */
    void RemoveItem(const Item* item);

    /**
     *  @brief Removes an item from the container.
     *  @details Does nothing if the item isn't in the container.
     *  @param ID ID of the item to be removed
     */
    void SafeRemoveItem(const std::string& ID);
    /**
     *  @brief Removes an item from the container.
     *  @details Does nothing if the item isn't in the container or the pointer is null.
     *  @param item pointer to the item to be removed
     */
    void SafeRemoveItem(const Item* item);

    /**
     *  @brief Checks whether the item of this ID is already a child of the container.
     *  @param ID ID of the item to be checked.
     *  @returns true if the item already is in the container.
     */
    bool IsIDTaken(const std::string& ID) const;

    /// @name Geometry
    /// As in Item, and flags the container for rearrangement.
    ///@{
    virtual void SetX(float x) override;
    virtual void SetY(float y) override;
    virtual void SetWidth(float value) override;
    virtual void SetHeight(float value) override;
    ///@}

    /// @name State
    /// As in Item, and applies to every child as well.
    ///@{
    virtual void MakeInvisible() override;
    virtual void MakeVisible() override;
    virtual void SetVisible(bool flag) override;
    virtual void MakeActive() override;
    virtual void MakeInactive() override;
    virtual void SetInactive(bool flag) override;
    virtual void Show() override;
    virtual void Hide() override;
    virtual void ConsumeClicks() override;
    virtual void LetClicksThrough() override;
    virtual void SetToWorld() override;
    virtual void SetToScreen() override;
    ///@}

    /**
     *  @brief Arranges the items.
     *  @details Called automatically on the first frame after getting dirty.
     */
    virtual void SetPositionsOfItems() = 0;

    /**
     *  @brief Flags the container for rearrangement on the next frame.
     */
    virtual void Order();
    /**
     *  @brief Clears the rearrangement flag.
     */
    virtual void DoNotOrder();

    /**
     *  @brief Flags the item for ordering if it is a container
     *  @param item pointer to an item
     */
    static void OrderIfContainer(Item* item);
    /**
     *  @brief Arranges children of the item right away if it is a container
     *  @param item pointer to an item
     */
    static void OrderImmediatelyIfContainer(Item* item);

    /**
     *  @brief Grows width and height to fit children.
     *  @details Grows from the top-left anchor only. VBox and HBox call it after arranging their children. Does nothing if the container is empty. Calls onResize if the dimensions have changed.
     */
    void ExpandToChildren();
    /**
     *  @brief Grows or shrinks width and height to fit children.
     *  @details Resizes from the top-left anchor only. Does nothing if the container is empty. Calls onResize if the dimensions have changed.
     */
    void FitToChildren();

    void GetProperties(std::vector<Property*>& out) override; ///< Item's, plus alignment

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

protected:
    /**
     *  @brief Constructor for derived containers.
     *  @details Sets colour to blank and priority to 10.
     *  @param i fxID of the new item
     */
    explicit Container(const std::string& i) : Item(i) {colour.SetColour(BLANK); priority = 10;}
    /**
     *  @brief Constructor for derived containers with different dimensions than the default ones.
     *  @details Sets colour to blank and priority to 10.
     *  @param i fxID of the new item
     *  @param w width
     *  @param h height
     */
    Container(const std::string& i, float w, float h) : Item(i, w, h) {colour.SetColour(BLANK); priority = 10;}

    std::unordered_map<std::string, Item*> Items; ///< children by ID
    std::vector<Item*> ItemsInDrawingOrder;        ///< children in the order they are arranged

    bool needsOrdering = false; ///< dirty arrangement of children
};

}

#endif // CPPFX_CONTAINER_H
