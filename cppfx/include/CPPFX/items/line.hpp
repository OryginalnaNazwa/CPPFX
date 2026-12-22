#ifndef CPPFX_LINE_H
#define CPPFX_LINE_H

#include <string>    // for string
#include <raylib.h>

#include "../base_item.hpp"
#include "../bases/shape.hpp"

/**
 *  @file
 *  @brief Contains Line.
 */

namespace CPPFX {

/**
 *  @class Line
 *  @brief Straight line.
 *  @details Has two modes of drawing: by end point or by angle and length. Doesn't use border.
 */
class Line : public Shape {
public:

    Line() : Item("Line"), Shape("Line") {}

    /**
     *  @brief Returns length of the line.
     *  @details Use it to smoothly go between methods of drawing, at least length wise.
     *  @returns Line's length.
     */
    float CalculateMyArea() const override;

    void DrawMyself() const override;

    //bool WasIClicked(Vector2 mousePosition) const override; // TODO FIX IT IT HAS A RECTANGULAR HIT DETECTION

    /**
     *  @brief Sets length of the line.
     *  @details Used only when drawing by length and angle.
     *  @param length new value of length
     *  @throws std::invalid_argument if the length is negative
     *  @note Uses width internally.
     */
    void SetLength(float length);
    float GetLength() const; ///< length used when drawing by length and angle
    /**
     *  @brief Sets the width of the line.
     *  @details In angle and length mode, sets the length directly.
     *  In point to point mode, moves the end point horizontally,
     *  setting the horizontal leg of the right triangle formed by the line.
     *  @param value new value
     *  @throws std::invalid_argument if value is negative, only in angle and length mode
     *  @see SetLength
     *  @see SetEndPoint
     */
    void SetWidth(float value) override;

    /**
     *  @brief Sets the height of the line.
     *  @details In angle and length mode, sets the length directly.
     *  In point to point mode, moves the end point vertically,
     *  setting the vertical leg of the right triangle formed by the line.
     *  @param value new value
     *  @throws std::invalid_argument if value is negative, only in angle and length mode
     *  @see SetLength
     *  @see SetEndPoint
     */
    void SetHeight(float value) override;

    /**
     *  @brief Returns the horizontal extent of the line.
     *  @details In point to point mode, returns the absolute horizontal distance between start and end points.
     *  In angle and length mode, returns the horizontal component of the length vector.
     *  @returns Horizontal leg of the bounding triangle.
     */
    float GetWidth() const override;

    /**
     *  @brief Returns the vertical extent of the line.
     *  @details In point to point mode, returns the absolute vertical distance between start and end points.
     *  In angle and length mode, returns the vertical component of the length vector.
     *  @returns Vertical leg of the bounding triangle.
     */
    float GetHeight() const override;

    /**
     *  @brief Returns the total height of the line's bounding box.
     *  @details GetHeight plus thickness, accounting for the physical space the line occupies.
     *  @returns Height with thickness.
     *  @see GetHeight
     */
    float GetTotalHeight() const override;

    /**
     *  @brief Returns the total width of the line's bounding box.
     *  @details GetWidth plus thickness, accounting for the physical space the line occupies.
     *  @returns Width with thickness.
     *  @see GetWidth
     */
    float GetTotalWidth() const override;

    /**
     *  @brief Sets the angle at which the line is drawn.
     *  @details Used only when drawing by length and angle.
     *  @param angle in degrees, clockwise from the X axis
     *  @throws std::out_of_range if the angle is beyond the 0 - 360 range.
     */
    void SetAngle(float angle);
    /**
     *  @brief Changes angle by a value.
     *  @details Change can be negative. Handles overflow and underflow.
     *  @param change how much the angle will move.
     */
    void IncreaseAngle(float change);
    float GetAngle() const; ///< in degrees

    /**
     *  @brief Sets the end of the line.
     *  @details Used only when the drawing method is set to pointToPoint. Updates the length too.
     *  @param x x coordinate of the end
     *  @param y y coordinate of the end
     *  @note Prints a warning if the end point is the same as the starting point.
     */
    void SetEndPoint(float x, float y);
    /**
     *  @brief Sets the end of the line.
     *  @details Used only when the drawing method is set to pointToPoint. Updates the length too.
     *  @param coordinates the end point
     *  @note Prints a warning if the end point is the same as the starting point.
     */
    void SetEndPoint(Vector2 coordinates);
    float GetEndX() const; ///< x of the end, as set by SetEndPoint
    float GetEndY() const; ///< y of the end, as set by SetEndPoint
    Vector2 GetEndPoint() const; ///< the end, as set by SetEndPoint

    /**
     *  @brief Sets the thickness of the line.
     *  @param thickness new value of thickness.
     *  @throws std::invalid_argument if the thickness is negative.
     */
    void SetThickness(float thickness);
    float GetThickness() const; ///< thickness of the line

    /**
     *  @brief Sets the drawing mode to from point to point.
     *  @details Set the end with SetEndPoint.
     */
    void DrawPointToPoint();
    /**
     *  @brief Sets the drawing mode to using length and angle.
     *  @details Set length and angle to draw it.
     */
    void DrawLengthAndAngle();
    /**
     *  @brief Sets drawing method.
     *  @param flag true - point to point, false - length and angle.
     */
    void SetDrawingMethod(bool flag);
    /**
     *  @brief Returns drawing method.
     *  @returns true - point to point, false - length and angle.
     */
    bool GetDrawingMethod() const;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

private:
    float thickness = 10.0f; ///< thickness of the line
    float angle = 0.0f; ///< angle at which the line will be drawn in degrees (from X axis clockwise, as y points down).
    float xEnd = xAnchor + width; ///< in point to point method: x of the point at which the line should end.
    float yEnd = yAnchor; ///< in point to point method: y of the point at which the line should end.
    bool pointToPoint = true; ///< method of drawing. False is based on angle and length (width)

    void CalculateLength(); ///< sets length (width) to the distance between the start and the end
};

}

#endif // CPPFX_LINE_H
