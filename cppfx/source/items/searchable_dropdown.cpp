#include "../../include/CPPFX/items/searchable_dropdown.hpp"
#include "../../include/CPPFX/properties/alignment.hpp"
#include "../../include/CPPFX/properties/colour.hpp"
#include "../../include/CPPFX/properties/font.hpp"
#include "../../include/CPPFX/bases/text_item.hpp"
#include <algorithm>  // for max

using namespace CPPFX;

void SearchableDropDown::DrawMyself() const {
    if (focused) {
        searchArea.DrawMyself();
        DrawList();
    } else {
        DrawHeader();
    }
    DrawFrame();
}

void SearchableDropDown::DoFocusAction(float dt) {
    FilterList();
    justOpened = false;
    if (!searchArea.IsFocused()) return;
    else searchArea.DoFocusAction(dt);
}

void SearchableDropDown::DoFocusAction(float dt, Vector2 mousePosition) {
    if (justOpened) {
        justOpened = false;
        return;
    }
    if (!WasIClicked(mousePosition)) {
        Defocus();
        return;
    }
    if (mousePosition.y < GetListTop()) {
        if (searchArea.WasIClicked(mousePosition)) searchArea.Focus();
        DoFocusAction(dt);
        return;
    }
    const int index = GetIndexAt(mousePosition.y);
    if (index >= 0 && (size_t)index < filtered.size()) {
        const std::string label = valuesInOrder[filtered[index]];
        SetCurrent(label);
        Defocus();
    } else if (values.empty()) {
        Defocus();
    }
}

void SearchableDropDown::Focus() {
    if (opensOnSecondClick) justOpened = true;
    DropDown<std::string>::Focus();
    FilterList(); // the opening frame is drawn before DoFocusAction gets to it
    searchArea.Show();
}

void SearchableDropDown::Defocus() {
    searchArea.ClearText();
    searchArea.Defocus();
    searchArea.Hide();
    DropDown<std::string>::Defocus();
}

void SearchableDropDown::SetX(float x) {
    DropDown<std::string>::SetX(x);
    searchArea.SetX(xAnchor);
}

void SearchableDropDown::SetY(float y) {
    DropDown<std::string>::SetY(y);
    searchArea.SetY(yAnchor);
}

void SearchableDropDown::SetWidth(float value) {
    DropDown<std::string>::SetWidth(value);
    searchArea.SetWidth(width);
}

void SearchableDropDown::SetHeight(float value) {
    DropDown<std::string>::SetHeight(value);
    searchArea.SetHeight(height);
}

void SearchableDropDown::SetToWorld() {
    DropDown<std::string>::SetToWorld();
    searchArea.SetToWorld();
}

void SearchableDropDown::SetToScreen() {
    DropDown<std::string>::SetToScreen();
    searchArea.SetToScreen();
}

void SearchableDropDown::MakeVisible() {
    DropDown<std::string>::MakeVisible();
    searchArea.MakeVisible();
}

void SearchableDropDown::MakeInvisible() {
    DropDown<std::string>::MakeInvisible();
    searchArea.MakeInvisible();
}

void SearchableDropDown::SetVisible(bool flag) {
    DropDown<std::string>::SetVisible(flag);
    searchArea.SetVisible(flag);
}

void SearchableDropDown::MakeActive() {
    DropDown<std::string>::MakeActive();
    searchArea.MakeActive();
}

void SearchableDropDown::MakeInactive() {
    DropDown<std::string>::MakeInactive();
    searchArea.MakeInactive();
}

void SearchableDropDown::SetInactive(bool flag) {
    DropDown<std::string>::SetInactive(flag);
    searchArea.SetInactive(flag);
}

void SearchableDropDown::SetTextMargin(float margin) {
    TextItem::SetTextMargin(margin);
    searchArea.SetTextMargin(margin);
}

void SearchableDropDown::ImmediatelyFocusSearchArea() {
    opensOnSecondClick = false;
}

void SearchableDropDown::SearchAreaFocusesOnSecondClick() {
    opensOnSecondClick = true;
}

void SearchableDropDown::SearchAreaShouldFocusOnSecondClick(bool should) {
    opensOnSecondClick = should;
}

bool SearchableDropDown::DoesSearchAreaFocusOnSecondClick() const {
    return opensOnSecondClick;
}

void SearchableDropDown::SetCustomSearch(const std::function<bool(const std::string&, const std::string&)>& search) {
    customSearch = search;
    filterDirty = true;
}

float SearchableDropDown::GetListContentHeight() const {
    return GetListContentHeight(filtered.size());
}

float SearchableDropDown::GetListContentHeight(size_t number) const {
    if (number == 0) return header.GetDividerThickness();
    return header.GetDividerThickness() + ((float)(number) * list.GetItemInListHeight()) + ((float)(number - 1) * list.GetDividerThickness());
}

void SearchableDropDown::GetParts(std::vector<Item*>& out) {
    DropDown<std::string>::GetParts(out);
    out.insert(out.end(), {&searchArea});
}

std::string SearchableDropDown::GetClassID() {
    return "SearchableDropDown";
}

void SearchableDropDown::HandleChangedLabels() {
    DropDown<std::string>::HandleChangedLabels();
    filterDirty = true;
    if (focused) FilterList(); // filtered holds indices, a removed label would leave them past the end
}

void SearchableDropDown::DrawList() const {
    float yCurrent = GetListTop();
    Color drawColour = colour.GetColour();
    if (list.colour.IsOverridden()) drawColour = list.colour.GetColour();
    CPPFX::Font drawFont = font;
    if (list.font.IsOverridden()) drawFont = list.font.GetOverride();

    DrawRectangleRec(::Rectangle{xAnchor, yCurrent, width, header.GetDividerThickness()}, header.dividerColour.GetColour());
    yCurrent += header.GetDividerThickness();

    for (size_t i = 0; i < filtered.size(); ++i) {
        const std::string& label = valuesInOrder[filtered[i]];

        Color rowColour = labelToColour.contains(label)
                                ? labelToColour.at(label).GetColour()
                                : drawColour;
        if ((int)i == hoveredRow) {
            rowColour = Colour::Blend(rowColour, list.hoveredColour.GetColour(), list.GetHoverBlendFactor());
        }

        DrawRectangleRec(::Rectangle{xAnchor, yCurrent, width, list.GetItemInListHeight()}, rowColour);
        DrawAlignedText(Alignment::CENTRE, label, drawFont,
                        xAnchor + textMargin, yCurrent + textMargin,
                        width - (2.0f * textMargin),
                        list.GetItemInListHeight() - (2.0f * textMargin));

        if (i + 1 < filtered.size()) {
            DrawRectangleRec(::Rectangle{xAnchor, yCurrent + list.GetItemInListHeight(), width, list.GetDividerThickness()}, list.dividerColour.GetColour());
        }
        yCurrent += GetRowPitch();
    }

    list.border.DrawMyself(xAnchor, GetListTop(), width, GetListContentHeight(filtered.size()));
}

void SearchableDropDown::DrawFrame() const {
    const float outer = std::max(header.border.GetThickness(), list.border.GetThickness());
    const float listSpan = focused
                         ? GetListContentHeight(filtered.size()) + (2.0f * list.border.GetThickness())
                         : 0.0f;
    border.DrawMyself(xAnchor - outer, yAnchor - header.border.GetThickness(),
                      width + (2.0f * outer),
                      height + (2.0f * header.border.GetThickness()) + listSpan);
}

void SearchableDropDown::FilterList() {
    const std::string& query = searchArea.GetText();
    if (!filterDirty && query == lastQuery) return;
    lastQuery = query;
    filterDirty = false;

    filtered.clear();
    for (size_t i = 0; i < valuesInOrder.size(); ++i) {
        const std::string& value = valuesInOrder[i];
        if (query.empty() || (customSearch ? customSearch(value, query) : DefaultSearch(value, query)))
            filtered.push_back(i);
    }
}

bool SearchableDropDown::DefaultSearch(const std::string& label, const std::string& query) const {
    return label.starts_with(query);
}
