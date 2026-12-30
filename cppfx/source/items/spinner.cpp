#include "../../include/CPPFX/items/spinner.hpp"
#include "../../include/CPPFX/macros.hpp"
#include "../../include/CPPFX/properties/alignment.hpp"
#include "../../include/CPPFX/mixins/numeric_value.hpp"
#include <stdexcept>  // for invalid_argument

using namespace CPPFX;

void Spinner::DrawMyself() const {
    DrawRectangleRec(::Rectangle{xAnchor, yAnchor, width - incrementButton.GetWidth(), height}, colour.GetColour());
    font.DrawAligned(numberFormat.Format(value), Alignment::CENTRE_LEFT,
                     xAnchor + valueMargin, yAnchor, width - valueMargin - incrementButton.GetWidth(), height);

    incrementButton.DrawMyself();
    decrementButton.DrawMyself();

    showBorder.DrawMyself(xAnchor, yAnchor, width - incrementButton.GetWidth(), height);
    border.DrawMyself(xAnchor - showBorder.GetThickness(), yAnchor - showBorder.GetThickness(), width + (2.0f * showBorder.GetThickness()), height + (2.0f * showBorder.GetThickness()));
}

void Spinner::DoHoverAction(float /*dt*/, const Vector2 mousePosition) {
    if (incrementButton.WasIClicked(mousePosition)) incrementButton.Hover(); else incrementButton.Dehover();
    if (decrementButton.WasIClicked(mousePosition)) decrementButton.Hover(); else decrementButton.Dehover();
}

void Spinner::DoFocusAction(float dt) {
    incrementButton.DoFocusAction(dt);
    decrementButton.DoFocusAction(dt);
}

void Spinner::DoFocusAction(float dt, Vector2 mousePosition) {
    if (incrementButton.WasIClicked(mousePosition)) {
        incrementButton.Focus();
        incrementButton.onClick.Arm();
    } else if (decrementButton.WasIClicked(mousePosition)) {
        decrementButton.Focus();
        decrementButton.onClick.Arm();
    }
    decrementButton.DoFocusAction(dt);
    incrementButton.DoFocusAction(dt);
}

void Spinner::Dehover() {
    Item::Dehover();
    incrementButton.Dehover();
    decrementButton.Dehover();
}

bool Spinner::WasIClicked(Vector2 mousePosition) const {
    const float right = incrementButton.GetX() + incrementButton.GetWidth();
    return mousePosition.x >= xAnchor && mousePosition.x <= right
        && mousePosition.y >= yAnchor && mousePosition.y <= yAnchor + height;
}

void Spinner::SetValue(float value) {
    NumericValue::SetValue(numberFormat.Round(ClampValue(value)));
}

void Spinner::SetStep(float step) {
    if (!IsValidValue(step) || step <= 0.0f) {
        CPPFX_THROW(std::invalid_argument, "step must be a positive finite number.");
    }
    if (StringToFloat(numberFormat.Format(step)) != step) {
        CPPFX_WARN("In " + GetFxID() + " " + ID + ": step has more decimals than numberFormat's precision - stepping might get stuck or skip values.");
    }
    stepValue = step;
    if (lowerBoundEnabled && upperBoundEnabled && step > (upperBound - lowerBound)) {
        CPPFX_WARN("In " + GetFxID() + " " + ID + ": step is more than the range from lower to upper bound.");
    }
}

float Spinner::GetStep() const {
    return stepValue;
}

void Spinner::AllowWrap() {
    allowWrap = true;
}

void Spinner::StopWrapping() {
    allowWrap = false;
}

void Spinner::SetWrap(const bool flag) {
    allowWrap = flag;
}

bool Spinner::IsWrapAllowed() const {
    return allowWrap;
}

void Spinner::SetValueMargin(float value) {
    if (value < 0.0f) {
        CPPFX_THROW(std::invalid_argument, "Negative value margin.");
    }
    valueMargin = value;
}

float Spinner::GetValueMargin() const {
    return valueMargin;
}

void Spinner::SetButtonsWidth(float value) {
    if (value < 0.0f) {
        CPPFX_THROW(std::invalid_argument, "Negative buttons' width.");
    }
    incrementButton.SetWidth(value);
    decrementButton.SetWidth(value);
    SetWidth(GetWidth());
}

void Spinner::SetX(float x) {
    Item::SetX(x);
    incrementButton.SetX(xAnchor + width + showBorder.GetThickness() - incrementButton.GetWidth());
    decrementButton.SetX(xAnchor + width + showBorder.GetThickness() - decrementButton.GetWidth());
}

void Spinner::SetY(float y) {
    Item::SetY(y);
    incrementButton.SetY(yAnchor);
    decrementButton.SetY(yAnchor + (height / 2.0f));
}

void Spinner::SetWidth(float value) {
    Item::SetWidth(value);
    incrementButton.SetX(xAnchor + width + showBorder.GetThickness() - incrementButton.GetWidth());
    decrementButton.SetX(xAnchor + width + showBorder.GetThickness() - decrementButton.GetWidth());
}

void Spinner::SetHeight(float value) {
    Item::SetHeight(value);
    incrementButton.SetHeight(height / 2.0f);
    decrementButton.SetHeight(height / 2.0f);
    decrementButton.SetY(yAnchor + (height / 2.0f));
}

float Spinner::GetTotalWidth() const {
    return Item::GetTotalWidth() + (2.0f * showBorder.GetThickness());
}

float Spinner::GetTotalHeight() const {
    return Item::GetTotalHeight() + (2.0f * showBorder.GetThickness());
}

void Spinner::SetToScreen() {
    screenBased = true;
    incrementButton.SetToScreen();
    decrementButton.SetToScreen();
}

void Spinner::SetToWorld() {
    screenBased = false;
    incrementButton.SetToWorld();
    decrementButton.SetToWorld();
}

void Spinner::GetCallbacks(std::vector<Callback*>& out) {
    out.insert(out.end(), {&incrementButton.onClick, &decrementButton.onClick}); // first, so the onChange they arm fires the same frame
    Item::GetCallbacks(out);
    out.insert(out.end(), {&incrementButton.onHover, &incrementButton.onDehover,
                           &decrementButton.onHover, &decrementButton.onDehover});
}

void Spinner::GetProperties(std::vector<Property*>& out) {
    Item::GetProperties(out);
    out.insert(out.end(), {&numberFormat, &font, &showBorder});
}

void Spinner::GetParts(std::vector<Item*>& out) {
    Item::GetParts(out);
    out.insert(out.end(), {&incrementButton, &decrementButton});
}

std::string Spinner::GetClassID() {
    return "Spinner";
}

void Spinner::Initialise() {
    const float DEFAULT_BORDER = 2.0f;
    const float DEFAULT_BUTTON_SIZE = 75.0f;
    const float HALFWAY_HEIGHT = height * 0.5f;
    const float HOVER_COLOUR_BLEND = 0.25f;

    showBorder.SetThickness(DEFAULT_BORDER);
    incrementButton.SetX(xAnchor + width + showBorder.GetThickness() + incrementButton.border.GetThickness());
    incrementButton.SetY(yAnchor);
    incrementButton.SetHeight(HALFWAY_HEIGHT);
    incrementButton.SetWidth(DEFAULT_BUTTON_SIZE);
    incrementButton.SetText("/\\");
    incrementButton.border.SetThickness(DEFAULT_BORDER);
    incrementButton.onClick.Set([this]() { Increment(); });
    decrementButton.SetX(xAnchor + width + showBorder.GetThickness() + decrementButton.border.GetThickness());
    decrementButton.SetY(yAnchor + HALFWAY_HEIGHT);
    decrementButton.SetHeight(HALFWAY_HEIGHT);
    decrementButton.SetWidth(DEFAULT_BUTTON_SIZE);
    decrementButton.SetText("\\/");
    decrementButton.border.SetThickness(DEFAULT_BORDER);
    decrementButton.onClick.Set([this]() { Decrement(); });
    incrementButton.DoNotTruncate();
    decrementButton.DoNotTruncate();
    incrementButton.DoNotExpandToTextAutomatically();
    decrementButton.DoNotExpandToTextAutomatically();

    decrementButton.hoveredColour.BlendTo(GREY, HOVER_COLOUR_BLEND);
    incrementButton.hoveredColour.BlendTo(GREY, HOVER_COLOUR_BLEND);
    decrementButton.SetHoverCallbacksToSwap();
    incrementButton.SetHoverCallbacksToSwap();

    SetWidth(GetWidth() + DEFAULT_BUTTON_SIZE);
}

void Spinner::Increment() {
    const float next = Step(value, stepValue, GetGridOrigin());
    if (!IsValidValue(next)) return; // stepped past the float range
    if (allowWrap && lowerBoundEnabled && upperBoundEnabled
        && next > upperBound && !AreNearlyEqual(next, upperBound)) {
        SetValue(lowerBound);
    } else SetValue(next);
}

void Spinner::Decrement() {
    const float next = Step(value, -stepValue, GetGridOrigin());
    if (!IsValidValue(next)) return; // stepped past the float range
    if (allowWrap && lowerBoundEnabled && upperBoundEnabled
        && next < lowerBound && !AreNearlyEqual(next, lowerBound)) {
        SetValue(upperBound);
    } else SetValue(next);
}
