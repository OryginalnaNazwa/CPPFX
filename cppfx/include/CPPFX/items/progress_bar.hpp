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
    void GetProperties(std::vector<Property*>& out) override; ///< ProgressItem's, plus barColour, sweep

    enum Shapes {FILL, SWEEP};

    Colour barColour{this, "barColour"}; ///< colour of the filled part and the sweep

    /**
     *  @brief Settings of SWEEP.
     */
    struct Sweep : public Property {
        friend ProgressBar;

        enum Motions {WRAP, BOUNCE}; ///< how the sweep moves

        /**
         *  @brief Sets the length of the sweeping chunk.
         *  @details On a segmented bar, rounded to whole segments, at least one.
         *  @param fraction of the inner width, default 0.25
         *  @throws std::invalid_argument if fraction is outside (0, 1]
         */
        void SetLength(float fraction);
        float GetLength() const;
        /**
         *  @param seconds how long one pass takes, default 1.5
         *  @throws std::invalid_argument if seconds is not positive
         */
        void SetPassDuration(float seconds);
        float GetPassDuration() const;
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
        Motions GetMotion() const;
        std::string GetMotionString() const;

        bool operator==(const Sweep& other) const { return length == other.length && passDuration == other.passDuration && motion == other.motion; }

    private:
        Sweep(Item* o, const std::string& i) : Property("Sweep", o, i), length(0.25f), passDuration(1.5f), motion(WRAP) {}
        float length; ///< fraction of the inner width
        float passDuration; ///< in seconds
        Motions motion;

        Motions StringToMotion(const std::string& motion) const;
        std::string MotionToString(Motions motion) const;
    } sweep{this, "sweep"};

    ProgressBar() : Item("ProgressBar"), ProgressItem("ProgressBar"),
                    shape(FILL), barMargin(5.0f), segmented(false), numberOfSegments(10), gapBetweenSegments(1.0f) { barColour.SetColour(GREEN); }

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
    Shapes GetShape() const;
    std::string GetShapeString() const;

    /**
     *  @param value distance between the edge of the bar and the filled part
     *  @throws std::invalid_argument if value is negative
     *  @note Prints a warning if it doesn't fit the bar. It's kept, and drawn clamped while it doesn't fit.
     */
    void SetBarMargin(float value);
    float GetBarMargin() const;
    /**
     *  @throws std::invalid_argument if value is less than 1
     *  @note Prints a warning if the gap no longer fits.
     */
    void SetNumberOfSegments(int value);
    int GetNumberOfSegments() const;
    /**
     *  @throws std::invalid_argument if value is negative
     *  @note Prints a warning if it doesn't fit the bar. It's kept, and drawn clamped while it doesn't fit.
     */
    void SetGapBetweenSegments(float value);
    float GetGapBetweenSegments() const;
    /**
     *  @brief Sets the number of segments and the gap between them.
     *  @throws std::invalid_argument if number is less than 1 or gap is negative
     *  @note Prints a warning if the gap doesn't fit. It's kept, and drawn clamped while it doesn't fit.
     */
    void SetSegments(int number, float gap);

    void Segmented();
    void Solid();
    void SetSegmented(bool flag);
    bool IsSegmented() const;

    void DoPassiveAction(float dt) override; ///< advances the animation

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

protected:
    Shapes shape;

    void DrawProgress() const override;
    void DrawSolid() const;
    void DrawSegments() const;
    void DrawSegment(int index) const; ///< draws one filled segment
    void DrawSweep() const;
    void DrawSegmentedSweep() const;

    ::Rectangle GetInnerRectangle() const; ///< the bar inside barMargin
    float GetSegmentWidth() const;
    int GetSweepSegments() const; ///< sweep length in whole segments, at least one
    float GetSweepPhase() const; ///< 0 - 1 through the current pass, motion applied

    float GetMaxBarMargin() const; ///< the largest margin that fits
    float GetEffectiveBarMargin() const; ///< the margin as drawn
    float GetMaxGap() const; ///< the largest gap that leaves every segment minimumSegmentWidth wide
    float GetEffectiveGap() const; ///< the gap as drawn

    Shapes StringToShape(const std::string& shape) const;
    std::string ShapeToString(Shapes shape) const;

private:
    float barMargin; ///< distance between the edge of the bar and the filled part
    bool segmented;
    int numberOfSegments;
    float gapBetweenSegments;

    static constexpr float minimumSegmentWidth = 1.0f; ///< in pixels
};

}

#endif // CPPFX_PROGRESS_BAR_H
