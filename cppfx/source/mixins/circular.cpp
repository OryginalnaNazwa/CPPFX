#include "../../include/CPPFX/mixins/circular.hpp"
#include "../../include/CPPFX/macros.hpp"
#include <stdexcept>  // for invalid_argument

using namespace CPPFX;

bool Circular::WasIClicked(Vector2 mousePosition) const {
    if (CheckCollisionPointCircle(mousePosition, {TranslateXToCentre(), TranslateYToCentre()}, GetRadius())) return true;
    return false;
}

void Circular::MakeCentreBased() {
    xyIsCentre = true;
}

void Circular::MakeTopLeftBased() {
    xyIsCentre = false;
}

void Circular::SetCoordinatesBase(bool flag) {
    xyIsCentre = flag;
}

bool Circular::IsAnchoredAtCentre() const {
    return xyIsCentre;
}

float Circular::TranslateXToCentre() const {
    if (xyIsCentre) {
        return xAnchor;
    } else {
        return xAnchor + GetRadius();
    }
}

float Circular::TranslateYToCentre() const {
    if (xyIsCentre) {
        return yAnchor;
    } else {
        return yAnchor + GetRadius();
    }
}

Vector2 Circular::TranslateXYToCentre() const {
    if (xyIsCentre) {
        return {xAnchor, yAnchor};
    } else {
        return {xAnchor + GetRadius(), yAnchor + GetRadius()};
    }
}

float Circular::TranslateXToCorner() const {
    if (xyIsCentre) {
        return xAnchor - GetRadius();
    } else {
        return xAnchor;
    }
}

float Circular::TranslateYToCorner() const {
    if (xyIsCentre) {
        return yAnchor - GetRadius();
    } else {
        return yAnchor;
    }
}

Vector2 Circular::TranslateXYToCorner() const {
    if (xyIsCentre) {
        return {xAnchor - GetRadius(), yAnchor - GetRadius()};
    } else {
        return {xAnchor, yAnchor};
    }
}

float Circular::GetRadius() const {
    return width / 2.0f;
}

void Circular::SetRadius(float radius) {
    if (radius < 0.0f) {
        CPPFX_THROW(std::invalid_argument, "Negative radius.");
    }
    if (radius == 0.0f) {
        CPPFX_WARN("In " + fxID + " " + ID + ": radius equals 0. Will not be visible and may break stuff.");
    }
    SetDimensions(radius * 2.0f);
}

float Circular::GetXTransformed() const {
    if (xyIsCentre) {
        return TranslateXToCorner();
    } else {
        return TranslateXToCentre();
    }
}

float Circular::GetYTransformed() const {
    if (xyIsCentre) {
        return TranslateYToCorner();
    } else {
        return TranslateYToCentre();
    }
}

Vector2 Circular::GetXYTransformed() const {
    if (xyIsCentre) {
        return TranslateXYToCorner();
    } else {
        return TranslateXYToCentre();
    }
}
