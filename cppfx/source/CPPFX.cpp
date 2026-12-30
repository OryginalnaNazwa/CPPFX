#include "../include/CPPFX/CPPFX.hpp"
#include <algorithm>   // for find, stable_sort
#include <compare>     // for operator<
#include <functional>  // for function
#include <utility>     // for pair, move
#include "../include/CPPFX/bases.hpp" // for Container

using namespace CPPFX;

#define CPPFX_STR_(x) #x
#define CPPFX_STR(x) CPPFX_STR_(x)
const char* const CPPFX::CPPFX_VERSION_STRING = "@(#)CPPFX "
    CPPFX_STR(CPPFX_VERSION_MAJOR) "." CPPFX_STR(CPPFX_VERSION_MINOR) "." CPPFX_STR(CPPFX_VERSION_PATCH);

// --- Main loop ---

void GUI::DoUI(Camera2D camera) {
    UpdateUI(camera);
    DrawUI(camera);
}

void GUI::UpdateUI(Camera2D camera) {
    float deltaTime = GetFrameTime();
    if (needsSorting) {
        SortOrder();
        needsSorting = false;
    }

    const Vector2 screenMouse = GetMousePosition();
    const Vector2 worldMouse  = GetScreenToWorld2D(screenMouse, camera);
    const bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

    HandleNewItems();
    CollectHits(screenMouse, worldMouse);
    UpdateHover();
    if (clicked) HandleClick();
    DoItemsActions(screenMouse, worldMouse, clicked, deltaTime);

    GrabArmedWidgets();
    DoCallbacks();

    if (needsSorting) {
        SortOrder();
        needsSorting = false;
    }
}

void GUI::DrawUI(Camera2D camera) const {
    bool inScreen = false; // called inside BeginMode2D
    for (const Item* item : ItemsInDrawingOrder) {
        if (!item->IsVisible()) continue;
        const bool wantScreen = screenBased || item->IsScreenBased();
        if (wantScreen != inScreen) {
            if (wantScreen) EndMode2D();
            else BeginMode2D(camera);
            inScreen = wantScreen;
        }
        item->DrawMyself();
    }
    if (inScreen) BeginMode2D(camera);
}

void GUI::Close() {
    ItemsInDrawingOrder.clear();
    Items.clear();
    for (auto& [id, n] : ItemsCounter) n = 0;
    needsSorting = false;
    graveyard.clear();
    hits.clear();
    hovered.clear();
}

// --- Adding items ---

TextField* GUI::AddTextField(const std::string& ID) {
    return AddItem<TextField>(ID);
}

PasswordField* GUI::AddPasswordField(const std::string& ID) {
    return AddItem<PasswordField>(ID);
}

NumericField* GUI::AddNumericField(const std::string& ID) {
    return AddItem<NumericField>(ID);
}

Label* GUI::AddLabel(const std::string& ID) {
    return AddItem<Label>(ID);
}

Button* GUI::AddButton(const std::string& ID) {
    return AddItem<Button>(ID);
}

PressedButton* GUI::AddPressedButton(const std::string& ID) {
    return AddItem<PressedButton>(ID);
}

CheckBox* GUI::AddCheckBox(const std::string& ID) {
    return AddItem<CheckBox>(ID);
}

RadioButton* GUI::AddRadioButton(const std::string& ID) {
    return AddItem<RadioButton>(ID);
}

RadioGroup* GUI::AddRadioGroup(const std::string& ID) {
    return AddItem<RadioGroup>(ID);
}

ComboBox* GUI::AddComboBox(const std::string& ID) {
    return AddItem<ComboBox>(ID);
}

SearchableDropDown* GUI::AddSearchableDropDown(const std::string& ID) {
    return AddItem<SearchableDropDown>(ID);
}

Workspace* GUI::AddWorkspace(const std::string& ID) {
    return AddItem<Workspace>(ID);
}

AnchorPane* GUI::AddAnchorPane(const std::string& ID) {
    return AddItem<AnchorPane>(ID);
}

VBox* GUI::AddVBox(const std::string& ID) {
    return AddItem<VBox>(ID);
}

HBox* GUI::AddHBox(const std::string& ID) {
    return AddItem<HBox>(ID);
}

Spinner* GUI::AddSpinner(const std::string& ID) {
    return AddItem<Spinner>(ID);
}

EditableSpinner* GUI::AddEditableSpinner(const std::string& ID) {
    return AddItem<EditableSpinner>(ID);
}

ProgressIndicator* GUI::AddProgressIndicator(const std::string& ID) {
    return AddItem<ProgressIndicator>(ID);
}

ProgressBar* GUI::AddProgressBar(const std::string& ID) {
    return AddItem<ProgressBar>(ID);
}

PieChart* GUI::AddPieChart(const std::string& ID) {
    return AddItem<PieChart>(ID);
}

Line* GUI::AddLine(const std::string& ID) {
    return AddItem<Line>(ID);
}

CPPFX::Square* GUI::AddSquare(const std::string& ID) {
    return AddItem<CPPFX::Square>(ID);
}

CPPFX::Rectangle* GUI::AddRectangle(const std::string& ID) {
    return AddItem<CPPFX::Rectangle>(ID);
}

Circle* GUI::AddCircle(const std::string& ID) {
    return AddItem<Circle>(ID);
}

Sprite* GUI::AddSprite(const std::string& ID) {
    return AddItem<Sprite>(ID);
}

Slider* GUI::AddSlider(const std::string& ID) {
    return AddItem<Slider>(ID);
}

// --- Removing items ---

void GUI::RemoveItem(const std::string& ID) {
    auto it = Items.find(ID);
    if (it == Items.end()) {
        CPPFX_THROW_GUI(std::out_of_range, "Item " + ID + " doesn't exist, cannot delete");
    }
    for (auto& [key, item] : Items) {
        if (auto* container = dynamic_cast<Container*>(item.get())) {
            container->SafeRemoveItem(ID);
        }
    }
    Item* removed = it->second.get();
    removed->DisarmCallbacks();
    std::erase(ItemsInDrawingOrder, removed);
    std::erase(hits, removed);
    std::erase(hovered, removed);
    graveyard.push_back(std::move(it->second));
    Items.erase(it);
}

void GUI::RemoveItem(Item* item) {
    if (!item) {
        CPPFX_THROW_GUI(std::invalid_argument, "Cannot delete Item: doesn't exist");
    }
    auto it = Items.find(item->GetID());
    if (it == Items.end() || it->second.get() != item) {
        CPPFX_THROW_GUI(std::out_of_range, "Item with the ID " + item->GetID() + " is not in the GUI.");
    }
    RemoveItem(item->GetID());
}

// --- Getting items ---

TextField* GUI::GetTextField(const std::string& ID) const {
    return GetItem<TextField>(ID);
}

PasswordField* GUI::GetPasswordField(const std::string& ID) const {
    return GetItem<PasswordField>(ID);
}

NumericField* GUI::GetNumericField(const std::string& ID) const {
    return GetItem<NumericField>(ID);
}

Label* GUI::GetLabel(const std::string& ID) const {
    return GetItem<Label>(ID);
}

Button* GUI::GetButton(const std::string& ID) const {
    return GetItem<Button>(ID);
}

PressedButton* GUI::GetPressedButton(const std::string& ID) const {
    return GetItem<PressedButton>(ID);
}

CheckBox* GUI::GetCheckBox(const std::string& ID) const {
    return GetItem<CheckBox>(ID);
}

RadioButton* GUI::GetRadioButton(const std::string& ID) const {
    return GetItem<RadioButton>(ID);
}

RadioGroup* GUI::GetRadioGroup(const std::string& ID) const {
    return GetItem<RadioGroup>(ID);
}

ComboBox* GUI::GetComboBox(const std::string& ID) const {
    return GetItem<ComboBox>(ID);
}

SearchableDropDown* GUI::GetSearchableDropDown(const std::string& ID) const {
    return GetItem<SearchableDropDown>(ID);
}

Workspace* GUI::GetWorkspace(const std::string& ID) const {
    return GetItem<Workspace>(ID);
}

AnchorPane* GUI::GetAnchorPane(const std::string& ID) const {
    return GetItem<AnchorPane>(ID);
}

VBox* GUI::GetVBox(const std::string& ID) const {
    return GetItem<VBox>(ID);
}

HBox* GUI::GetHBox(const std::string& ID) const {
    return GetItem<HBox>(ID);
}

Spinner* GUI::GetSpinner(const std::string& ID) const {
    return GetItem<Spinner>(ID);
}

EditableSpinner* GUI::GetEditableSpinner(const std::string& ID) const {
    return GetItem<EditableSpinner>(ID);
}

ProgressIndicator* GUI::GetProgressIndicator(const std::string& ID) const {
    return GetItem<ProgressIndicator>(ID);
}

ProgressBar* GUI::GetProgressBar(const std::string& ID) const {
    return GetItem<ProgressBar>(ID);
}

PieChart* GUI::GetPieChart(const std::string& ID) const {
    return GetItem<PieChart>(ID);
}

Line* GUI::GetLine(const std::string& ID) const {
    return GetItem<Line>(ID);
}

CPPFX::Square* GUI::GetSquare(const std::string& ID) const {
    return GetItem<Square>(ID);
}

CPPFX::Rectangle* GUI::GetRectangle(const std::string& ID) const {
    return GetItem<Rectangle>(ID);
}

Circle* GUI::GetCircle(const std::string& ID) const {
    return GetItem<Circle>(ID);
}

Sprite* GUI::GetSprite(const std::string& ID) const {
    return GetItem<Sprite>(ID);
}

Slider* GUI::GetSlider(const std::string& ID) const {
    return GetItem<Slider>(ID);
}

// --- Checking items ---

bool GUI::IsIDTaken(const std::string& ID) const {
    return Items.contains(ID);
}

bool GUI::HasItem(const std::string& ID) const {
    return IsIDTaken(ID);
}

std::unordered_set<std::string> GUI::GetItemsIDs() const {
    std::unordered_set<std::string> ids;
    for (const auto& [key, value] : Items) {
        ids.insert(key);
    }
    return ids;
}

size_t GUI::GetTotalItemCount(const std::string& fxID) const {
    auto it = ItemsCounter.find(fxID);
    return it == ItemsCounter.end() ? 0 : it->second;
}

bool GUI::IsItemContainer(const std::string& ID) const {
    return IsContainer(GetItem<Item>(ID));
}

bool GUI::IsContainer(const Item* item) {
    return dynamic_cast<const Container*>(item);
}

// --- Automatic IDs ---

std::string GUI::GetAutomaticIDPrefix() {
    return "GUI_AUTO_";
}

bool GUI::IsIDAutomatic(const std::string& ID) {
    return ID.starts_with(GetAutomaticIDPrefix());
}

// --- Priority ---

void GUI::SetHighestPriority(const std::string& ID) {
    Item* item = nullptr;
    try {
        item = Items.at(ID).get();
    } catch (const std::out_of_range& e) {
        CPPFX_THROW_GUI(std::out_of_range, "No item with the ID " + ID + " exists, cannot set it priority to highest");
    }
    if (item->GetPriority() != 0) {
        if (needsSorting) {
            SortOrder();
        }
        size_t highestPriority = ItemsInDrawingOrder.back()->GetPriority();
        item->SetPriority(highestPriority);
        needsSorting = true;
    } else {
        CPPFX_WARN("Item" + ID + " is already at highest priority.");
    }
}

void GUI::SetAboveHighestPriority(const std::string& ID) {
    Item* item = nullptr;
    try {
        item = Items.at(ID).get();
    } catch (const std::out_of_range& e) {
        CPPFX_THROW_GUI(std::out_of_range, "No item with the ID " + ID + " exists, cannot set it priority to highest - 1");
    }
    if (item->GetPriority() != 0) {
        if (needsSorting) {
            SortOrder();
        }
        size_t highestPriority = ItemsInDrawingOrder.back()->GetPriority();
        item->SetPriority(highestPriority);
        if (item->GetPriority() != 0) {
            item->MoveUpPriority();
        } else CPPFX_WARN("Other items already have the highest possible priority (0), setting item" + ID + " priority to 0.");
        needsSorting = true;
    } else {
        CPPFX_WARN("Item" + ID + " is already at highest priority.");
    }
}

void GUI::SetLowestPriority(const std::string& ID) {
    Item* item = nullptr;
    try {
        item = Items.at(ID).get();
    } catch (const std::out_of_range& e) {
        CPPFX_THROW_GUI(std::out_of_range, "No item with the ID " + ID + " exists, cannot set it priority to lowest");
    }
    if (needsSorting) {
        SortOrder();
    }
    size_t lowestPriority = ItemsInDrawingOrder.front()->GetPriority();
    item->SetPriority(lowestPriority);
    needsSorting = true;
}

void GUI::SetBelowLowestPriority(const std::string& ID) {
    Item* item = nullptr;
    try {
        item = Items.at(ID).get();
    } catch (const std::out_of_range& e) {
        CPPFX_THROW_GUI(std::out_of_range, "No item with the ID " + ID + " exists, cannot set it priority to lowest + 1");
    }
    if (needsSorting) {
        SortOrder();
    }
    size_t lowestPriority = ItemsInDrawingOrder.front()->GetPriority();
    item->SetPriority(lowestPriority);
    item->MoveDownPriority();
    needsSorting = true;
}

void GUI::SortOrder() {
    std::stable_sort(ItemsInDrawingOrder.begin(), ItemsInDrawingOrder.end(), [](const Item* a, const Item* b) {
        return a->GetPriority() > b->GetPriority();
    });
}

// --- Focus ---

void GUI::DefocusItems() {
    for (auto& [key, item] : Items) {
        if (item->IsFocused()) item->Defocus();
    }
}

// --- Global setters ---

void GUI::SetGlobalPrimaryColour(Colour colour) {
    for (auto& [key, item] : Items) {
        item->colour.SetColour(colour.GetColour());
    }
}

void GUI::SetGlobalPrimaryColour(Color color) {
    for (auto& [key, item] : Items) {
        item->colour.SetColour(color);
    }
}

void GUI::SetGlobalPrimaryColour(const std::string& colour) {
    for (auto& [key, item] : Items) {
        item->colour.SetColour(colour);
    }
}

void GUI::SetGlobalFont(CPPFX::Font font) {
    for (Property* property : GetAllProperties()) {
        if (auto itemFont = dynamic_cast<CPPFX::Font*>(property)) {
            *itemFont = font;
        } else if (auto overrideFont = dynamic_cast<OverrideFont*>(property)) {
            if (overrideFont->IsOverridden()) overrideFont->SetFont(font);
        }
    }
}

void GUI::SetGlobalFont(::Font font) {
    for (Property* property : GetAllProperties()) {
        if (auto itemFont = dynamic_cast<CPPFX::Font*>(property)) {
            itemFont->SetFont(font);
        } else if (auto overrideFont = dynamic_cast<OverrideFont*>(property)) {
            if (overrideFont->IsOverridden()) overrideFont->SetFont(font);
        }
    }
}

void GUI::GlobalFitToText() {
    for (auto& [key, item] : Items) {
        auto textItem = dynamic_cast<TextItem*>(item.get());
        if (textItem && textItem->IsExpandingToTextAutomatically()) {
            textItem->FitToText();
        }
    }
}

void GUI::SetGlobalBorder(const Border& border) {
    for (auto& [key, item] : Items) {
        item->border = border;
    }
}

void GUI::SetGlobalBorder(float thickness) {
    for (auto& [key, item] : Items) {
        item->border.SetThickness(thickness);
    }
}

void GUI::SetGlobalBorder(float thickness, const Colour& colour) {
    for (auto& [key, item] : Items) {
        item->border.SetThickness(thickness);
        item->border.colour.SetColour(colour);
    }
}

void GUI::SetGlobalBorder(float thickness, const Colour& colour,
                          const std::function<void(const Border& border, float x, float y, float width, float height)>& drawingMethod) {
    for (auto& [key, item] : Items) {
        item->border.SetThickness(thickness);
        item->border.colour.SetColour(colour);
        item->border.SetDrawingMethod(drawingMethod);
    }
}

void GUI::SetGlobalNumberFormat(const NumberFormat& format) {
    for (auto& [key, item] : Items) {
        // without parts on purpose: EditableSpinner refreshes its text when its format differs from the edit area's
        std::vector<Property*> properties;
        item->GetProperties(properties);
        for (Property* property : properties) {
            if (auto numberFormat = dynamic_cast<NumberFormat*>(property)) *numberFormat = format;
        }
    }
}

void GUI::SetGlobalCallback(const std::string& ID, const std::function<void()>& func) {
    for (Callback* callback : FindCallbacks(ID)) {
        callback->Set(func);
    }
}

void GUI::SetGlobalCallback(const std::string& ID, const std::function<void(Item*)>& func) {
    for (Callback* callback : FindCallbacks(ID)) {
        if (func) callback->Set([func, item = callback->GetOwner()]() { func(item); });
        else callback->Clear();
    }
}

// --- Global coordinate system ---

void GUI::SetGlobalScreenBased() {
    screenBased = true;
}

void GUI::SetGlobalWorldBased() {
    screenBased = false;
}

void GUI::SetGlobalCoordinateBase(bool flag) {
    screenBased = flag;
}

bool GUI::IsGlobalScreenBased() const {
    return screenBased;
}

// --- Helpers for adding and getting items ---

void GUI::CreateItem(std::unique_ptr<Item>& item) {
    ItemsInDrawingOrder.push_back(item.get());
    Items.insert({item->GetID(), std::move(item)});
    needsSorting = true;
}

void GUI::CreateItemID(std::unique_ptr<Item>& item, const std::string& ID) {
    if (item->GetFxID().empty()) CPPFX_THROW_GUI(std::runtime_error, "No fxID was set for a widget!");
    if (IsIDAutomatic(ID)) CPPFX_THROW_GUI(std::invalid_argument, "ID " + ID + " would collide with automatic IDs.");
    if (ID.empty()) {
        size_t currentCount = ItemsCounter[item->GetFxID()];
        std::string newID = GetAutomaticIDPrefix() + item->GetFxID() + "_" + std::to_string(currentCount);
        item->SetID(newID);
    } else {
        if (IsIDTaken(ID)) CPPFX_THROW_GUI(std::invalid_argument, "ID " + ID + " already taken.");
        item->SetID(ID);
    }
    ItemsCounter[item->GetFxID()]++;
}

Container* GUI::GetContainer(const std::string& ID) const {
    return GetItem<Container>(ID);
}

// --- Steps of the main loop ---

void GUI::HandleNewItems() {
    for (auto& item : ItemsInDrawingOrder) {
        if (item->IsFresh()) {
            item->DisarmCallbacks();
            item->MakeOld();
        }
    }
}

void GUI::CollectHits(Vector2 screenMouse, Vector2 worldMouse) {
    hits.clear();
    if (!IsCursorOnScreen()) return;
    for (auto it = ItemsInDrawingOrder.rbegin(); it != ItemsInDrawingOrder.rend(); ++it) {
        Item* item = *it;
        if (item->IsInactive()) continue;
        const bool screen = screenBased || item->IsScreenBased();
        if (!item->WasIClicked(screen ? screenMouse : worldMouse)) continue;
        hits.push_back(item);
        if (item->DoesEatClicks()) return;
    }
}

void GUI::UpdateHover() {
    for (Item* item : hovered)
        if (std::ranges::find(hits, item) == hits.end()) item->Dehover();
    for (Item* item : hits) item->Hover();  // only arms onHover on the false→true change
    hovered = hits;                          // reuses capacity, no allocation once warmed up
}

void GUI::HandleClick() {
    for (auto& [key, item] : Items) {
        if (item->IsFocused() && std::ranges::find(hits, item.get()) == hits.end() ) item->Defocus();
    }
    for (auto& item : hits) {
        if (!item->IsFocused()) item->Focus();
        item->onClick.Arm();
    }
}

void GUI::DoItemsActions(Vector2 screenMouse, Vector2 worldMouse, bool clicked, float dt) {
    for (auto& item : ItemsInDrawingOrder) {
        if (item->IsInactive()) continue;
        item->DoPassiveAction(dt);
        if (item->IsHovered()) {
            const bool screen = screenBased || item->IsScreenBased();
            item->DoHoverAction(dt, screen ? screenMouse : worldMouse);
        }
        if (!item->IsFocused()) continue;
        if (clicked) {
            const bool screen = screenBased || item->IsScreenBased();
            item->DoFocusAction(dt, screen ? screenMouse : worldMouse);
        } else {
            item->DoFocusAction(dt);
        }
    }
}

void GUI::GrabArmedWidgets() {
    for (const auto& item : ItemsInDrawingOrder) {
        if (item->HasArmedCallbacks()) {
            ArmedCallbacksIDs.push_back(item->GetID());
        }
    }
}

void GUI::DoCallbacks() {
    for (const auto& id : ArmedCallbacksIDs) {
        auto it = Items.find(id);
        if (it != Items.end()) it->second->DoCallbacks();
    }
    ArmedCallbacksIDs.clear();
    graveyard.clear();
}

// --- Helpers for global setters ---

std::vector<Callback*> GUI::FindCallbacks(const std::string& ID) const {
    std::vector<Callback*> found;
    for (auto& [key, item] : Items) {
        for (Callback* callback : item->Callbacks()) {
            // composites list some of their parts' callbacks too, e.g. onClick of Spinner's buttons
            if (callback->GetOwner() == item.get() && callback->GetID() == ID) found.push_back(callback);
        }
    }
    if (found.empty()) CPPFX_WARN("No item has a callback named " + ID + ". Nothing was set.");
    return found;
}

std::vector<Property*> GUI::GetAllProperties() const {
    std::vector<Item*> items;
    for (auto& [key, item] : Items) {
        items.push_back(item.get());
    }
    // both vectors grow while being looped over, so that parts of parts and properties of properties get their turn
    for (size_t i = 0; i < items.size(); i++) {
        items[i]->GetParts(items);
    }

    std::vector<Property*> properties;
    for (Item* item : items) {
        item->GetProperties(properties);
    }
    for (size_t i = 0; i < properties.size(); i++) {
        properties[i]->GetProperties(properties);
    }
    return properties;
}
