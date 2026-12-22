#ifndef CPPFX_PROGRESS_BAR_H
#define CPPFX_PROGRESS_BAR_H

#include <string>    // for string
#include <raylib.h>

#include "../base_item.hpp"
#include "../properties/colour.hpp"
#include "../bases/progress_item.hpp"

/**
 *  @file
 *  @brief Contains ProgressBar.
 */

namespace CPPFX {

/**
 *  @class ProgressBar
 *  @brief Horizontal progress bar.
 *  @details FILL fills up, SWEEP is a chunk moving across. Either can be solid or segmented.
 *           While indefinite, FILL is replaced by SWEEP. Sweep's own settings are in sweep.
 */
class ProgressBar : public ProgressItem {
public:
    /// See the class description
    enum Shapes {FILL, SWEEP};

    Colour barColour{this, "barColour"}; ///< colour of the filled part and the sweep

    /**
     *  @brief Settings of SWEEP.
     */
    struct Sweep : public Property {
        friend ProgressBar;

        /// How the sweep moves: WRAP starts over from the left, BOUNCE goes there and back
        enum Motions {WRAP, BOUNCE};

        /**
         *  @brief Sets the length of the sweeping chunk.
         *  @details On a segmented bar, rounded to whole segments, at least one.
         *  @param fraction of the inner width, default 0.25
         *  @throws std::invalid_argument if fraction is outside (0, 1]
         */
        void SetLength(float fraction);
        float GetLength() const; ///< fraction of the inner width
        /**
         *  @param seconds how long one pass takes, default 1.5
         *  @throws std::invalid_argument if seconds is not positive
         */
        void SetPassDuration(float seconds);
        float GetPassDuration() const; ///< in seconds
        /**
         *  @param motion WRAP or BOUNCE, default WRAP
         *  @throws std::invalid_argument if motion is outside the enum
         */
        void SetMotion(Motions motion);
        /**
         *  @param motion name of the motion, e.g. "BOUNCE"
         *  @throws std::invalid_argument if the name is unknown
         */
        void SetMotion(const std::string& motion);
        Motions GetMotion() const; ///< current motion
        std::string GetMotionString() const; ///< current motion's name, e.g. "WRAP"

        bool operator==(const Sweep& other) const { return length == other.length && passDuration == other.passDuration && motion == other.motion; } ///< same settings

    private:
        /// o is the owner, i the ID
        Sweep(Item* o, const std::string& i) : Property("Sweep", o, i) {}
        float length = 0.25f; ///< fraction of the inner width
        float passDuration = 1.5f; ///< in seconds
        Motions motion = WRAP; ///< how the sweep moves

        Motions StringToMotion(const std::string& motion) const; ///< ignores capitalisation; throws std::invalid_argument if the name is unknown
        std::string MotionToString(Motions motion) const; ///< throws std::invalid_argument if motion is outside the enum
    } sweep{this, "sweep"}; ///< settings of SWEEP

    ProgressBar() : Item("ProgressBar"), ProgressItem("ProgressBar") { barColour.SetColour(GREEN); }

    void DoPassiveAction(float dt) override; ///< advances the animation

    /**
     *  @param shape FILL or SWEEP
     *  @throws std::invalid_argument if shape is outside the enum
     */
    void SetShape(Shapes shape);
    /**
     *  @param shape name of the shape, e.g. "SWEEP"
     *  @throws std::invalid_argument if the name is unknown
     */
    void SetShape(const std::string& shape);
    Shapes GetShape() const; ///< current shape
    std::string GetShapeString() const; ///< current shape's name, e.g. "FILL"

    /**
     *  @brief Sets the distance between the edge of the bar and the filled part.
     *  @param value in pixels, default 5
     *  @throws std::invalid_argument if value is negative
     *  @note Prints a warning if it doesn't fit the bar. It's kept, and drawn clamped while it doesn't fit.
     */
    void SetBarMargin(float value);
    float GetBarMargin() const; ///< the margin as set, even if it doesn't fit

    void Segmented(); ///< draws the bar in segments
    void Solid(); ///< draws the bar in one piece. Default
    void SetSegmented(bool flag); ///< true - segmented, false - solid
    bool IsSegmented() const; ///< true if segmented

    /**
     *  @brief Sets how many segments the segmented bar has.
     *  @param value number of segments, default 10
     *  @throws std::invalid_argument if value is less than 1
     *  @note Prints a warning if the gap no longer fits.
     */
    void SetNumberOfSegments(int value);
    int GetNumberOfSegments() const; ///< how many segments the segmented bar has
    /**
     *  @brief Sets the distance between segments.
     *  @param value in pixels, default 1
     *  @throws std::invalid_argument if value is negative
     *  @note Prints a warning if it doesn't fit the bar. It's kept, and drawn clamped while it doesn't fit.
     */
    void SetGapBetweenSegments(float value);
    float GetGapBetweenSegments() const; ///< the gap as set, even if it doesn't fit
    /**
     *  @brief Sets the number of segments and the gap between them.
     *  @param number number of segments
     *  @param gap distance between segments, in pixels
     *  @throws std::invalid_argument if number is less than 1 or gap is negative
     *  @note Prints a warning if the gap doesn't fit. It's kept, and drawn clamped while it doesn't fit.
     */
    void SetSegments(int number, float gap);

    void GetProperties(std::vector<Property*>& out) override; ///< ProgressItem's, plus barColour, sweep

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

protected:
    Shapes shape = FILL; ///< shape drawn while definite

    void DrawProgress() const override; ///< draws the background, then the current shape
    void DrawSolid() const; ///< draws a solid FILL
    void DrawSegments() const; ///< draws a segmented FILL
    void DrawSegment(int index) const; ///< draws one filled segment
    void DrawSweep() const; ///< draws a solid SWEEP
    void DrawSegmentedSweep() const; ///< draws a segmented SWEEP

    ::Rectangle GetInnerRectangle() const; ///< the bar inside barMargin
    float GetSegmentWidth() const; ///< width of one segment, with the gap as drawn
    int GetSweepSegments() const; ///< sweep length in whole segments, at least one
    float GetSweepPhase() const; ///< 0 - 1 through the current pass, motion applied

    float GetMaxBarMargin() const; ///< the largest margin that fits
    float GetEffectiveBarMargin() const; ///< the margin as drawn
    float GetMaxGap() const; ///< the largest gap that leaves every segment minimumSegmentWidth wide
    float GetEffectiveGap() const; ///< the gap as drawn

    Shapes StringToShape(const std::string& shape) const; ///< ignores capitalisation; throws std::invalid_argument if the name is unknown
    std::string ShapeToString(Shapes shape) const; ///< throws std::invalid_argument if shape is outside the enum

private:
    float barMargin = 5.0f; ///< distance between the edge of the bar and the filled part
    float gapBetweenSegments = 1.0f; ///< in pixels
    int numberOfSegments = 10; ///< always at least 1
    bool segmented = false; ///< whether the bar is drawn in segments

    static constexpr float minimumSegmentWidth = 1.0f; ///< in pixels
};

}

#endif // CPPFX_PROGRESS_BAR_H
