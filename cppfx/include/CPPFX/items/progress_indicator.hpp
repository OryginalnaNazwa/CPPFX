#ifndef CPPFX_PROGRESS_INDICATOR_H
#define CPPFX_PROGRESS_INDICATOR_H

#include <limits>    // for numeric_limits
#include <string>    // for string
#include <raylib.h>

#include "../base_item.hpp"
#include "../properties/colour.hpp"
#include "../mixins/circular.hpp"
#include "../bases/progress_item.hpp"

/**
 *  @file
 *  @brief Contains ProgressIndicator.
 */

namespace CPPFX {

/**
 *  @class ProgressIndicator
 *  @brief Round progress indicator.
 *  @details DOTS and ARC are spinners, CIRCLE fills like a pie, RING like a ring.
 *           While indefinite, spinners are drawn as they are and the others are replaced by indefiniteShape.
 *           Width is the diameter. Each shape's own settings are in dots, arc and ring. For a bar, use ProgressBar.
 */
class ProgressIndicator : public ProgressItem, public virtual Circular {
public:
    /// See the class description
    enum Shapes {DOTS, ARC, CIRCLE, RING};

    Colour trackColour{this, "trackColour"}; ///< unfilled part of CIRCLE and RING, and behind ARC. BLANK by default

    /**
     *  @brief Settings of DOTS.
     */
    struct Dots : public Property {
        friend ProgressIndicator;

        /**
         *  @param count number of dots, default 8
         *  @throws std::invalid_argument if count is less than 1
         */
        void SetCount(int count);
        int GetCount() const; ///< number of dots
        /**
         *  @param fraction radius of a dot as a fraction of the indicator's radius, default 1/6
         *  @throws std::invalid_argument if fraction is outside (0, 1)
         */
        void SetSize(float fraction);
        float GetSize() const; ///< fraction of the indicator's radius
        /**
         *  @brief Sets how many dots fade behind the leading one.
         *  @details Dots past the trail are drawn at the minimum alpha. Default is all of them.
         *  @throws std::invalid_argument if length is negative
         */
        void SetTrailLength(int length);
        int GetTrailLength() const; ///< how many dots fade behind the leading one
        /**
         *  @param alpha the faintest a dot gets, default 0.15
         *  @throws std::invalid_argument if alpha is outside 0 - 1
         */
        void SetMinimumAlpha(float alpha);
        float GetMinimumAlpha() const; ///< the faintest a dot gets
        /**
         *  @param seconds how long one revolution takes, default 1
         *  @throws std::invalid_argument if seconds is not positive
         */
        void SetRevolutionDuration(float seconds);
        float GetRevolutionDuration() const; ///< in seconds

        /// Same settings
        bool operator==(const Dots& other) const {
            return count == other.count && size == other.size && trailLength == other.trailLength
                && minimumAlpha == other.minimumAlpha && revolutionDuration == other.revolutionDuration;
        }

    private:
        /// o is the owner, i the ID
        Dots(Item* o, const std::string& i) : Property("Dots", o, i) {}
        int count = 8; ///< number of dots
        float size = 1.0f / 6.0f; ///< fraction of the radius
        int trailLength = std::numeric_limits<int>::max(); ///< how many dots fade behind the leading one
        float minimumAlpha = 0.15f; ///< the faintest a dot gets
        float revolutionDuration = 1.0f; ///< in seconds
    } dots{this, "dots"}; ///< settings of DOTS

    /**
     *  @brief Settings of ARC.
     */
    struct Arc : public Property {
        friend ProgressIndicator;

        /**
         *  @param degrees default 90
         *  @throws std::invalid_argument if degrees is outside (0, 360)
         */
        void SetLength(float degrees);
        float GetLength() const; ///< in degrees
        /**
         *  @param fraction of the radius, default 0.2. 1 makes it a wedge.
         *  @throws std::invalid_argument if fraction is outside (0, 1]
         */
        void SetThickness(float fraction);
        float GetThickness() const; ///< fraction of the radius
        /**
         *  @param seconds how long one revolution takes, default 1
         *  @throws std::invalid_argument if seconds is not positive
         */
        void SetRevolutionDuration(float seconds);
        float GetRevolutionDuration() const; ///< in seconds

        bool operator==(const Arc& other) const { return length == other.length && thickness == other.thickness && revolutionDuration == other.revolutionDuration; } ///< same settings

    private:
        /// o is the owner, i the ID
        Arc(Item* o, const std::string& i) : Property("Arc", o, i) {}
        float length = 90.0f; ///< in degrees
        float thickness = 0.2f; ///< fraction of the radius
        float revolutionDuration = 1.0f; ///< in seconds
    } arc{this, "arc"}; ///< settings of ARC

    /**
     *  @brief Settings of RING.
     */
    struct Ring : public Property {
        friend ProgressIndicator;

        /**
         *  @param fraction of the radius, default 0.2. 1 makes it a CIRCLE.
         *  @throws std::invalid_argument if fraction is outside (0, 1]
         */
        void SetThickness(float fraction);
        float GetThickness() const; ///< fraction of the radius

        bool operator==(const Ring& other) const { return thickness == other.thickness; } ///< same settings

    private:
        /// o is the owner, i the ID
        Ring(Item* o, const std::string& i) : Property("Ring", o, i) {}
        float thickness = 0.2f; ///< fraction of the radius
    } ring{this, "ring"}; ///< settings of RING

    ProgressIndicator() : Item("ProgressIndicator", 100.0f, 100.0f), ProgressItem("ProgressIndicator") { trackColour.SetColour(BLANK); }

    void DoPassiveAction(float dt) override; ///< advances the animation

    /**
     *  @param shape DOTS, ARC, CIRCLE or RING
     *  @throws std::invalid_argument if shape is outside the enum
     */
    void SetShape(Shapes shape);
    /**
     *  @param shape name of the shape, e.g. "RING"
     *  @throws std::invalid_argument if the name is unknown
     */
    void SetShape(const std::string& shape);
    Shapes GetShape() const; ///< current shape
    std::string GetShapeString() const; ///< current shape's name, e.g. "DOTS"

    /**
     *  @brief Sets the shape drawn while indefinite, if the main shape can't be drawn without a value.
     *  @param shape DOTS or ARC
     *  @throws std::invalid_argument for shapes that need a value
     */
    void SetIndefiniteShape(Shapes shape);
    /**
     *  @param shape name of the shape, e.g. "DOTS"
     *  @throws std::invalid_argument if the name is unknown or the shape needs a value
     */
    void SetIndefiniteShape(const std::string& shape);
    Shapes GetIndefiniteShape() const; ///< shape drawn while indefinite if the main one can't be
    std::string GetIndefiniteShapeString() const; ///< its name, e.g. "DOTS"

    /** @brief Fills and spins clockwise. Default. */
    void MakeClockwise();
    void MakeCounterclockwise(); ///< fills and spins counterclockwise
    void SetClockwise(bool flag); ///< true - clockwise, false - counterclockwise
    bool IsClockwise() const; ///< true if clockwise

    /**
     *  @brief Sets where CIRCLE and RING start filling, and where the spinners start.
     *  @param degrees 0 is 3 o'clock, -90 is 12 o'clock. Default -90.
     */
    void SetStartAngle(float degrees);
    float GetStartAngle() const; ///< in degrees

    void GetProperties(std::vector<Property*>& out) override; ///< ProgressItem's, plus trackColour, dots, arc, ring

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

protected:
    Shapes shape = DOTS; ///< main shape
    Shapes indefiniteShape = DOTS; ///< drawn while indefinite if shape can't be
    float startAngle = -90.0f; ///< in degrees
    bool clockwise = true; ///< direction of filling and spinning

    void DrawProgress() const override; ///< draws the shape from GetDrawnShape
    void DrawValue() const override; ///< centred on the circle
    void DrawBorder() const override; ///< around the circle
    void DrawDots() const; ///< draws DOTS
    void DrawArc() const; ///< draws ARC
    void DrawCircleFill() const; ///< draws CIRCLE
    void DrawRingFill() const; ///< draws RING
    void DrawFill(float innerRadius) const; ///< draws CIRCLE and RING; an inner radius of 0 draws a pie

    Shapes GetDrawnShape() const; ///< shape, or indefiniteShape if shape can't be drawn while indefinite
    float GetSpinAngle(float revolutionDuration) const; ///< current rotation of a spinner, in degrees

    static bool IsIndefiniteCapable(Shapes shape); ///< true if the shape can be drawn without a value
    Shapes StringToShape(const std::string& shape) const; ///< ignores capitalisation; throws std::invalid_argument if the name is unknown
    std::string ShapeToString(Shapes shape) const; ///< throws std::invalid_argument if shape is outside the enum
};

}

#endif // CPPFX_PROGRESS_INDICATOR_H
