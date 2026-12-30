#ifndef CPPFX_H
#define CPPFX_H

#include <cstddef>        // for size_t
#include <functional>     // for function
#include <unordered_map>  // for unordered_map
#include <memory>         // for allocator, unique_ptr, make_unique
#include <stdexcept>      // for out_of_range, runtime_error
#include <string>         // for string, basic_string, operator+, char_traits
#include <unordered_set>  // for unordered_set, operator==
#include <vector>         // for vector
#include <concepts>       // for concepts

#include "base_item.hpp"  // for Item
#include "properties.hpp" // for Colour
#include "raylib.h"       // for Camera2D, Vector2, Color
#include "items.hpp" // for items. Needs it, otherwise you'd need to include more files than just this one.

/**
 *  @file
 *  @brief Entry point of CPPFX: the GUI controller.
 *  @details The only header users need to include. Defines CPPFX::GUI, which
 *           owns every widget it creates. Call UpdateUI in your update part once. Call DrawUI once in your drawing part between BeginMode2D
 *           and EndMode2D, and Close before CloseWindow. Or call DoUI() once in the drawing part.
 *           Also defines the CPPFX_VERSION macros for compile-time checks.
 */

/**
 * @name Version
 * @brief CPPFX version
 * @details CPPFX_VERSION = MAJOR * 10000 + MINOR * 100 + PATCH, so 1.23.4 would be 102304.
 * @{
 */
#define CPPFX_VERSION_MAJOR 0
#define CPPFX_VERSION_MINOR 46
#define CPPFX_VERSION_PATCH 0
#define CPPFX_VERSION ((CPPFX_VERSION_MAJOR * 10000) + (CPPFX_VERSION_MINOR * 100) + CPPFX_VERSION_PATCH)
/** @} */

/**
 *  @brief Throws an exception with ID of the GUI
 *  @param ex exception type
 *  @param msg exception message
 */
#define CPPFX_THROW_GUI(ex, msg) throw ex(std::string("In GUI ") + this->ID + ": " + (msg))

namespace CPPFX {

extern const char* const CPPFX_VERSION_STRING; ///< e.g. "@(#)CPPFX 1.23.4". The start makes it findable in a binary with what(1)

/**
 * @class GUI
 * @brief Primary controller class for GUI elements.
 */
class GUI {
public:
    std::string ID = ""; ///< for differentiating between different GUI instances.

    /**
     *  @brief Default constructor for GUI.
     */
    GUI() = default;

    /**
     *  @brief Calls Close()
     */
    ~GUI() { Close(); }

    /**
     *  @brief Updates and draws the GUI.
     *  @details Calls UpdateUI and then DrawUI. Use those two instead if you want to keep updating and drawing separate.
     *  @param camera raylib's camera instance, the one being passed to BeginMode2D()
     *  @note Use this in your main loop, once per frame.
     *  @warning Must be between Begin/EndMode2D if screenBased items or GUI is used.
     *  @see UpdateUI
     *  @see DrawUI
     */
    void DoUI(Camera2D camera);

    /**
     *  @brief Handles interaction, updates the items and executes callbacks.
     *  @details Draws nothing, so it can be called before BeginDrawing().
     *  @param camera raylib's camera instance, the same one DrawUI gets. Used to find what the mouse is over.
     *  @note Call it once per frame, before DrawUI.
     *  @warning Don't use it together with DoUI, the items would get updated twice.
     *  @see DrawUI
     */
    void UpdateUI(Camera2D camera);

    /**
     *  @brief Draws the visible items, the ones with the highest priority on top.
     *  @details Doesn't change the items.
     *  @param camera raylib's camera instance, the one being passed to BeginMode2D()
     *  @note Call it once per frame, after UpdateUI.
     *  @warning Must be between Begin/EndMode2D if screenBased items or GUI is used.
     *  @see UpdateUI
     */
    void DrawUI(Camera2D camera) const;

    /**
     *  @brief Closes the GUI
     *  @details Call in OpenGL context (before CloseWindow). Cleans up and destroys items.
     *  @note Treat it like you would CloseWindow().
     */
    void Close();

    /**
     *  @brief Adds item of given type.
     *  @details If the parameter is empty, ID is created automatically.
     *  @param ID ID of the created item, defaults to empty.
     *  @returns a pointer to the newly created item.
     *  @throws std::invalid_argument if ID is taken or starts with the automatic prefix ("GUI_AUTO_"), see GetAutomaticIDPrefix
     *  @throws std::runtime_error if the widget has no fxID
     *  @tparam T widget type, must be derived from Item.
     */
    template <typename T>
    T* AddItem(const std::string& ID = "") requires std::derived_from<T, Item> && std::default_initializable<T> {
        std::unique_ptr<Item> item = std::make_unique<T>();
        CreateItemID(item, ID);
        auto pointer = dynamic_cast<T*>(item.get());
        CreateItem(item);
        return pointer;
    }
    /**
     *  @brief Adds a widget of this type.
     *  @param ID ID of the created item. Defaults to "", the library creates the ID then.
     *  @returns raw pointer to the created item, owned by GUI. Valid until Close or RemoveItem.
     *  @throws std::invalid_argument if ID is taken or starts with the automatic prefix ("GUI_AUTO_")
     *  @see AddItem
     */
    TextField* AddTextField(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    PasswordField* AddPasswordField(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    NumericField* AddNumericField(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    Label* AddLabel(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    Button* AddButton(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    PressedButton* AddPressedButton(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    CheckBox* AddCheckBox(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    RadioButton* AddRadioButton(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    RadioGroup* AddRadioGroup(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     *  @tparam T type of values held in the DropDown. std::string adds methods for when label and value are the same.
     */
    template <typename T>
    DropDown<T>* AddDropDown(const std::string& ID = "") {
        return AddItem<DropDown<T>>(ID);
    }
    /**
     *  @copydoc AddTextField
     */
    ComboBox* AddComboBox(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    SearchableDropDown* AddSearchableDropDown(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     *  @tparam T type of values held in the list. Must be able to be turned into std::string, either by type or by supplied method.
     */
    template <typename T>
    List<T>* AddList(const std::string& ID = "") {
        return AddItem<List<T>>(ID);
    }
    /**
     *  @copydoc AddTextField
     */
    Workspace* AddWorkspace(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    AnchorPane* AddAnchorPane(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    VBox* AddVBox(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    HBox* AddHBox(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    Spinner* AddSpinner(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    EditableSpinner* AddEditableSpinner(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    ProgressIndicator* AddProgressIndicator(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    ProgressBar* AddProgressBar(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    PieChart* AddPieChart(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    Line* AddLine(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    Square* AddSquare(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    Rectangle* AddRectangle(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    Circle* AddCircle(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    Sprite* AddSprite(const std::string& ID = "");
    /**
     *  @copydoc AddTextField
     */
    Slider* AddSlider(const std::string& ID = "");

    /**
     *  @brief Removes an item.
     *  @details Also removes from any containers that hold it.
     *  @param ID ID of the item to be removed.
     *  @throws std::out_of_range if the item of given ID doesn't exist.
     *  @warning Makes any pointer to the item invalid after successful removal.
     */
    void RemoveItem(const std::string& ID);
    /**
     *  @brief Removes an item.
     *  @details Also removes from any containers that hold it.
     *  @param item pointer to the item to be deleted.
     *  @throws std::invalid_argument if the pointer is null
     *  @throws std::out_of_range if there's no such item in this GUI
     *  @warning Makes any pointer to the item invalid after successful removal.
     */
    void RemoveItem(Item* item);

    /**
     *  @brief Gets an item of the specified type.
     *  @param ID ID of the item to be returned.
     *  @tparam T type of the item to be returned
     *  @returns A pointer to the item, owned by GUI, valid until Close or RemoveItem.
     *  @throws std::runtime_error if the type is incorrect for the given item.
     *  @throws std::out_of_range if no item with given ID exists.
     */
    template <typename T>
    T* GetItem(const std::string& ID) const requires std::derived_from<T, Item> {
        try {
            auto* ptr = dynamic_cast<T*>(Items.at(ID).get());
            if (!ptr) CPPFX_THROW_GUI(std::runtime_error, "Item with the ID " + ID + " is not a " + T::GetClassID());
            return ptr;
        } catch (const std::out_of_range&) {
            CPPFX_THROW_GUI(std::out_of_range, "No item with ID " + ID + " exists");
        }
    }
    /**
     *  @brief Gets an item of this widget type.
     *  @param ID ID of the wanted item.
     *  @return Pointer to the specified item, owned by GUI, valid until Close or RemoveItem.
     *  @throws std::out_of_range if the item of given ID doesn't exist.
     *  @throws std::runtime_error if the item isn't of the right type.
     */
    TextField* GetTextField(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    PasswordField* GetPasswordField(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    NumericField* GetNumericField(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    Label* GetLabel(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    Button* GetButton(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    PressedButton* GetPressedButton(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    CheckBox* GetCheckBox(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     *  @note It's a CheckBox with shape.
     */
    RadioButton* GetRadioButton(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    RadioGroup* GetRadioGroup(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     *  @tparam T type of value held in DropDown.
     */
    template <typename T>
    DropDown<T>* GetDropDown(const std::string& ID) const {
        return GetItem<DropDown<T>>(ID);
    }
    /**
     *  @copydoc GetTextField
     */
    ComboBox* GetComboBox(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    SearchableDropDown* GetSearchableDropDown(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     *  @tparam T type of value held in the List.
     */
    template <typename T>
    List<T>* GetList(const std::string& ID) const {
       return GetItem<List<T>>(ID);
    }
    /**
     *  @copydoc GetTextField
     */
    Workspace* GetWorkspace(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    AnchorPane* GetAnchorPane(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    VBox* GetVBox(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    HBox* GetHBox(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    Spinner* GetSpinner(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    EditableSpinner* GetEditableSpinner(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    ProgressIndicator* GetProgressIndicator(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    ProgressBar* GetProgressBar(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    PieChart* GetPieChart(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    Line* GetLine(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    Square* GetSquare(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    Rectangle* GetRectangle(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    Circle* GetCircle(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    Sprite* GetSprite(const std::string& ID) const;
    /**
     *  @copydoc GetTextField
     */
    Slider* GetSlider(const std::string& ID) const;

    /**
     * @brief Checks whether ID already exists.
     * @param ID string to be checked.
     * @returns true if already taken.
     */
    bool IsIDTaken(const std::string& ID) const;
    /**
     *  @brief Checks whether the item of the given ID exists.
     *  @details alias for IsIDTaken
     *  @param ID ID of the item to check
     *  @return true if the item exists.
     */
    bool HasItem(const std::string& ID) const;
    /**
     *  @brief Grabs IDs of all items currently in GUI.
     *  @returns a set of IDs of all items.
     */
    std::unordered_set<std::string> GetItemsIDs() const;
    /**
     * @brief Checks how many widgets of this type were created in total since creation or last Close.
     * @param fxID widget type name
     * @return number of how many widgets of this type were created or 0 if there weren't any (or fxID is invalid)
     */
    size_t GetTotalItemCount(const std::string& fxID) const;

    /**
     * @brief Checks whether the item of specified ID is a container.
     * @param ID ID of the item to be checked
     * @returns true if the item is a container.
     * @see GetItem
     */
    bool IsItemContainer(const std::string& ID) const;
    /**
     *  @brief Checks whether the item is a container
     *  @param item pointer to an item
     *  @returns true if it is a container
     */
    static bool IsContainer(const Item* item);

    /**
     *  @brief Returns the prefix used to create IDs when user has specified none.
     *  @returns the prefix (GUI_AUTO_)
     */
    static std::string GetAutomaticIDPrefix();

    /**
     *  @brief Checks whether the given ID has been generated automatically.
     *  @details Checks if it starts with the prefix.
     *  @param ID string to be checked
     *  @see GetAutomaticIDPrefix
     *  @returns true if yes.
     */
    static bool IsIDAutomatic(const std::string& ID);

    /**
     *  @brief Gives the item the highest priority any item currently has.
     *  @details The item ties with the current highest; use SetAboveHighestPriority
     *           to put it strictly on top. Sorts the drawing order first, if needed.
     *  @param ID ID of the item whose priority will be changed.
     *  @throws std::out_of_range if no item with the ID exists.
     *  @note Prints a warning (debug builds only) if the item already has priority 0.
     *  @see Item::SetPriority
     */
    void SetHighestPriority(const std::string& ID);
    /**
     *  @brief Gives the item a priority one above the highest any item currently has.
     *  @details Sorts the drawing order first, if needed. If the highest is already 0,
     *           the item ties at 0 instead.
     *  @param ID ID of the item whose priority will be changed.
     *  @throws std::out_of_range if no item with the ID exists.
     *  @note Prints a warning (debug builds only) if the item already has
     *        priority 0, or if it has to tie at 0.
     *  @see Item::SetPriority
     */
    void SetAboveHighestPriority(const std::string& ID);
    /**
     *  @brief Gives the item the lowest priority any item currently has.
     *  @details The item ties with the current lowest; use SetBelowLowestPriority
     *           to put it strictly at the bottom. Sorts the drawing order first, if needed.
     *  @param ID ID of the item whose priority will be changed.
     *  @throws std::out_of_range if no item with the ID exists.
     *  @see Item::SetPriority
     */
    void SetLowestPriority(const std::string& ID);
    /**
     *  @brief Gives the item a priority one below the lowest any item currently has.
     *  @details Sorts the drawing order first, if needed.
     *  @param ID ID of the item whose priority will be changed.
     *  @throws std::out_of_range if no item with the ID exists.
     *  @see Item::SetPriority
     */
    void SetBelowLowestPriority(const std::string& ID);

    /**
     *  @brief Sorts the drawing order by priority.
     *  @details Done automatically on the next UpdateUI after adding an item or
     *           using the priority methods above. Call it yourself after
     *           changing priority directly on an item (Item::SetPriority),
     *           which the GUI can't detect.
     */
    void SortOrder();

    /**
     *  @brief Defocuses all items.
     *  @details For taking focus away without a click elsewhere, e.g. when switching screens. Items react as they
     *           do to losing focus: dropdowns close, NumericField reads its text.
     *  @see Item::Defocus
     */
    void DefocusItems();

    /**
     *  @brief Sets primary colour of all items.
     *  @details Primary is the Item::colour field. Sets ALL and only currently existing items.
     *  @param colour colour to be set
     */
    void SetGlobalPrimaryColour(Colour colour);
    /// @copydoc SetGlobalPrimaryColour(Colour)
    void SetGlobalPrimaryColour(Color colour);
    /**
     *  @copydoc SetGlobalPrimaryColour(Colour)
     *  @throws std::invalid_argument if the input is empty or the literal is malformed
     *  @throws std::out_of_range if the name isn't a known colour
     */
    void SetGlobalPrimaryColour(const std::string& colour);

    /**
     *  @brief Sets every font in all items, including ones in embedded parts.
     *  @details Copies all settings: loaded font, size, spacing, colour. Sets ALL and only currently existing items.
     *           Overrides (e.g. DropDown's header.font) are changed only if they are set, others follow the item's font anyway.
     *  @param font font to be set
     */
    void SetGlobalFont(CPPFX::Font font);
    /**
     *  @overload
     *  @details Changes only the loaded font. Size, spacing and colour stay as they were.
     *  @throws std::invalid_argument if the font is not loaded correctly
     */
    void SetGlobalFont(::Font font);
    /**
     *  @brief Fits all items that expand to text automatically to their text.
     *  @details Useful after SetGlobalFont, as setting a font doesn't resize items. Overwrites dimensions set by hand.
     *           Fits ALL and only currently existing items.
     *  @see TextItem::FitToText
     *  @see TextItem::ExpandToTextAutomatically
     */
    void GlobalFitToText();

    /**
     *  @brief Sets the border of all items.
     *  @details Border is the Item::border field. Other borders (e.g. CheckBox's clickBorder) stay as they were.
     *           Copies all settings. Sets ALL and only currently existing items.
     *  @param border border to be set
     */
    void SetGlobalBorder(const Border& border);
    /**
     *  @overload
     *  @details Changes only the thickness.
     *  @throws std::invalid_argument if thickness is negative
     */
    void SetGlobalBorder(float thickness);
    /**
     *  @overload
     *  @details Changes only the thickness and the colour.
     *  @throws std::invalid_argument if thickness is negative
     */
    void SetGlobalBorder(float thickness, const Colour& colour);
    /**
     *  @overload
     *  @throws std::invalid_argument if thickness is negative
     *  @see Border::SetDrawingMethod
     */
    void SetGlobalBorder(float thickness, const Colour& colour,
                         const std::function<void(const Border& border, float x, float y, float width, float height)>& drawingMethod);

    /**
     *  @brief Sets number format of all items that have one.
     *  @details Sets ALL and only currently existing items. NumericField shows the new format after its next SetValue.
     *  @param format format to be set
     */
    void SetGlobalNumberFormat(const NumberFormat& format);

    /**
     *  @brief Sets the given callback in all items that have it.
     *  @details Replaces callbacks set before. Sets ALL and only currently existing items.
     *           Callbacks of embedded parts (e.g. Spinner's buttons) stay as they were.
     *  @param ID name of the callback, e.g. "onClick"
     *  @param func function that callbacks will call, empty to clear them
     *  @note Prints a warning if no item has such a callback.
     */
    void SetGlobalCallback(const std::string& ID, const std::function<void()>& func);
    /**
     *  @overload
     *  @param ID name of the callback, e.g. "onClick"
     *  @param func function that callbacks will call, gets the item the callback belongs to. Empty to clear them
     */
    void SetGlobalCallback(const std::string& ID, const std::function<void(Item*)>& func);

    /**
     *  @brief Overrides the items so all work in Screen coordinates.
     */
    void SetGlobalScreenBased();
    /**
     *  @brief Turns off the override so every item works in its own coordinate system.
     *  @see SetGlobalScreenBased
     *  @see Item::SetToScreen
     *  @see Item::SetToWorld
     */
    void SetGlobalWorldBased();
    /**
     *  @brief Sets whether the items will be screen based or world based.
     *  @param flag true - screen, false - world.
     */
    void SetGlobalCoordinateBase(bool flag);
    /**
     *  @brief Checks the global coordinate system flag.
     *  @returns true if screen based, false if world.
     */
    bool IsGlobalScreenBased() const;

private:
    std::unordered_map<std::string, std::unique_ptr<Item>> Items; ///< lookup map by ID
    std::vector<Item*> ItemsInDrawingOrder; ///< items in reverse priority order — back is the highest priority, so that the items with highest priority end up drawn on top
    std::unordered_map<std::string, size_t> ItemsCounter; ///< each newly created item increments its counter. Used for auto IDs.

    std::vector<std::string> ArmedCallbacksIDs; ///< items whose callbacks will run this frame
    std::vector<std::unique_ptr<Item>> graveyard; ///< removed items, kept alive until this frame's callbacks are done
    std::vector<Item*> hits; ///< items under the cursor, topmost first
    std::vector<Item*> hovered; ///< last frame's hits

    bool screenBased = false; ///< global flag for whether the items are drawn in screen coordinates or their own
    bool needsSorting = false; ///< whether ItemsInDrawingOrder has to be sorted

    /**
     *  @brief Adds item to the drawing order and moves its ownership into the map
     *  @details Sets needsSorting to true.
     *  @param item unique pointer to the item created elsewhere. Left empty afterwards.
     */
    void CreateItem(std::unique_ptr<Item>& item);
    /**
     *  @brief Creates an ID for a new item.
     *  @details The default ID follows a pattern: GUI_AUTO_ + fxID + _ + number of items of this type created so far, e.g GUI_AUTO_Label_0, GUI_AUTO_Label_1...
     *  @param item unique pointer to the newly created item.
     *  @param ID ID to be given to the new item. If empty, an automatic ID is generated.
     *  @throws std::invalid_argument on duplicate IDs or if ID would collide with automatic ones
     *  @throws std::runtime_error if a widget created lacks fxID
     *  @see GetAutomaticIDPrefix
     */
    void CreateItemID(std::unique_ptr<Item>& item, const std::string& ID = "");

    Container* GetContainer(const std::string& ID) const; ///< the item as a Container; throws like GetItem

    void HandleNewItems(); ///< disarms callbacks armed before the item's first frame
    void CollectHits(Vector2 screenMouse, Vector2 worldMouse); ///< finds active items under the cursor, down to the first one that eats clicks
    void UpdateHover(); ///< hovers and dehovers items and arms hover callbacks
    void HandleClick(); ///< moves focus to the hit items and arms their onClick
    void DoItemsActions(Vector2 screenMouse, Vector2 worldMouse, bool clicked, float dt); ///< does passive, hover and focus actions
    void GrabArmedWidgets(); ///< collects IDs of items with armed callbacks
    void DoCallbacks(); ///< executes the callbacks and destroys removed items

    std::vector<Callback*> FindCallbacks(const std::string& ID) const; ///< callbacks of the given ID from all items, without the ones from their parts
    std::vector<Property*> GetAllProperties() const; ///< properties of all items and their parts, including properties inside properties
};

}

#endif // CPPFX_H
