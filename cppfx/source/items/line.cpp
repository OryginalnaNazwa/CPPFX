#include "../../include/CPPFX/items/line.hpp"
#include "../../include/CPPFX/macros.hpp"
#include <cmath>      // for sqrt, pow, cos, sin, abs, fmod
#include <stdexcept>  // for invalid_argument, out_of_range

using namespace CPPFX;

void Line::DrawMyself() const {
    if (pointToPoint) {
        DrawLineEx({xAnchor, yAnchor}, {xEnd, yEnd}, thickness, colour.GetColour());
    } else {
        DrawLineEx({xAnchor, yAnchor},
                   {xAnchor + std::cos(angle * DEG2RAD) * width,
                    yAnchor + std::sin(angle * DEG2RAD) * width},
                    thickness, colour.GetColour());
    }
}

float Line::CalculateMyArea() const {
    if (pointToPoint) {
        return sqrt(pow((xEnd - xAnchor), 2) + pow((yEnd - yAnchor), 2));
    }
    return GetLength();
}

void Line::DrawPointToPoint() {
    pointToPoint = true;
}

void Line::DrawLengthAndAngle() {
    pointToPoint = false;
}

void Line::SetDrawingMethod(bool flag) {
    pointToPoint = flag;
}

bool Line::GetDrawingMethod() const {
    return pointToPoint;
}

void Line::SetEndPoint(float x, float y) {
    if (x == xAnchor && y == yAnchor) {
        CPPFX_WARN("In Line " + ID + ": new end coordinates are the same as the start coordinates. The line will not be visible.");
    }
    xEnd = x;
    yEnd = y;
    CalculateLength();
}

void Line::SetEndPoint(Vector2 coordinates) {
    SetEndPoint(coordinates.x, coordinates.y);
}

float Line::GetEndX() const {
    return xEnd;
}

float Line::GetEndY() const {
    return yEnd;
}

Vector2 Line::GetEndPoint() const {
    return Vector2{xEnd, yEnd};
}

void Line::SetLength(float length) {
    if (length < 0.0f) {
        CPPFX_THROW(std::invalid_argument, "Negative length.");
    }
    width = length;
}

float Line::GetLength() const {
    return width;
}

void Line::SetAngle(float angle) {
    if (angle < 0.0f || angle > 360.0f) {
        CPPFX_THROW(std::out_of_range, "Angle beyond the valid range [0 - 360].");
    }
    this->angle = angle;
}

void Line::IncreaseAngle(float change) {
    angle += change;
    if (angle < 0.0f || angle > 360.0f) {
        angle = std::fmod(angle, 360.0f);
    }
    if (angle < 0.0f) {
        angle = 360.0f + angle;
    }
}

float Line::GetAngle() const {
    return angle;
}

void Line::SetThickness(float thickness) {
    if (thickness < 0.0f) {
        CPPFX_THROW(std::invalid_argument, "Negative thickness of the line.");
    }
    this->thickness = thickness;
}

float Line::GetThickness() const {
    return thickness;
}

void Line::SetWidth(float value) {
    if (pointToPoint) {
        xEnd = xAnchor + value; // set horizontal cathetus
    } else {
        SetLength(value); // in a&l mode, width means length
    }
}

void Line::SetHeight(float value) {
    if (pointToPoint) {
        yEnd = yAnchor + value; // set vertical cathetus
    } else {
        SetLength(value);
    }
}

float Line::GetWidth() const {
    if (pointToPoint) {
        return std::abs(xEnd - xAnchor);
    } else {
        return std::abs(std::cos(angle * DEG2RAD) * width);
    }
}

float Line::GetHeight() const {
    if (pointToPoint) {
        return std::abs(yEnd - yAnchor);
    } else {
        return std::abs(std::sin(angle * DEG2RAD) * width);
    }
}

float Line::GetTotalWidth() const {
    if (pointToPoint) {
        return std::abs(xEnd - xAnchor) + thickness;
    } else {
        return std::abs(std::cos(angle * DEG2RAD) * width) + thickness;
    }
}

float Line::GetTotalHeight() const {
    if (pointToPoint) {
        return std::abs(yEnd - yAnchor) + thickness;
    } else {
        return std::abs(std::sin(angle * DEG2RAD) * width) + thickness;
    }
}

std::string Line::GetClassID() {
    return "Line";
}

void Line::CalculateLength() {
    width = CalculateMyArea();
}
