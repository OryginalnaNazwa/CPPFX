#ifndef CPPFX_SLIDER_HPP_INCLUDED
#define CPPFX_SLIDER_HPP_INCLUDED

#include "../base_item.hpp"
#include "../mixins/numeric_bounds.hpp"

namespace CPPFX {

class Slider : public virtual Item, public virtual NumericBoundsLocked {
public:
    Colour barColour;
    Colour smallerCircleColour;

    Slider() : Item("Slider") {
        height = 20.0f;
        barColour.SetColour(GREY);
        smallerCircleColour.SetColour(DARKGREY);
        SetUpperBound(1.0f);
        SetLowerBound(0.0f);
    }

    void DoFocusAction(float dt) override;
    void DoFocusAction(float dt, Vector2 mousePosition) override;
    void DrawMyself() const override;
    bool WasIClicked(Vector2 mousePosition) const override;

    void SetFraction(float fraction);
    float GetFraction() const;

    float GetTotalHeight() const override;
    float GetTotalWidth() const override;

    void SetBarThickness(float factorOfHeight);
    float GetBarThickness() const;
    void SetHandleRadius(float radius);
    float GetHandleRadius() const;
    void SetSmallerCircleRadius(float radius);
    float GetSmallerCircleRadius() const;

    static std::string GetClassID();

protected:
    float barWidthFactor = 0.5f;
    float handleRadius = 20.0f;
    float smallerCircleRadius = 10.0f;

    void SetFromOffset(float offset);
};

}

#endif // SLIDER_HPP_INCLUDED
