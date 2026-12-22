#ifndef CPPFX_ALIGNMENT_H
#define CPPFX_ALIGNMENT_H

#include <cstddef>   // for nullptr_t
#include <string>    // for string
#include <raylib.h>

#include "property.hpp"

/**
 *  @file
 *  @brief Contains Alignment.
 */

namespace CPPFX {

/**
 *  @class Alignment
 *  @brief 3 x 3 alignment grid for text display or containers arrangement.
 */
class Alignment : public Property {
public:
    /**
     *  @brief Alignments matrix.
     */
    enum Alignments {
        TOP_LEFT,       TOP_CENTRE,     TOP_RIGHT,
        CENTRE_LEFT,    CENTRE,         CENTRE_RIGHT,
        BOTTOM_LEFT,    BOTTOM_CENTRE,  BOTTOM_RIGHT,
        //aliases (convenience and reuse of axes)
        LEFT = CENTRE_LEFT,
        RIGHT = CENTRE_RIGHT,
        TOP = TOP_CENTRE,
        UP = TOP_CENTRE,
        ABOVE = TOP_CENTRE,
        BOTTOM = BOTTOM_CENTRE,
        DOWN = BOTTOM_CENTRE,
        UNDER = BOTTOM_CENTRE,
        MIDDLE = CENTRE,
        TOP_CENTER = TOP_CENTRE,
        CENTER_LEFT = CENTRE_LEFT,
        CENTER = CENTRE,
        BOTTOM_CENTER = BOTTOM_CENTRE,
        CENTER_RIGHT = CENTRE_RIGHT
    };

    /**
     *  @brief Default constructor
     *  @details Sets alignment to top left.
     */
    explicit Alignment(Item* owner = nullptr, const std::string& ID = "") : Property("Alignment", owner, ID) {}
    /**
     *  @brief Makes Alignment(nullptr) pick the owner constructor rather than the string literal one.
     */
    explicit Alignment(std::nullptr_t) : Alignment(static_cast<Item*>(nullptr)) {}
    /**
     *  @brief Constructor for setting alignment using enum value.
     */
    Alignment(const Alignments& a) : Property("Alignment"), alignment(a) {}
    /**
     *  @brief Constructor for setting alignment using string.
     *  @throws std::invalid_argument if the string is not a known alignment
     *  @see StringToAlignment
     */
    Alignment(const std::string& a) : Property("Alignment"), alignment(StringToAlignment(a)) {}
    /**
     *  @overload
     */
    Alignment(const char* a) : Property("Alignment"), alignment(StringToAlignment(a)) {}

    /**
     *  @brief Sets the alignment based on a string.
     *  @details Normalises by toupper only.
     *  @param alignment string of the alignment
     *  @throws std::invalid_argument if the parameter is not in the Alignments enum
     */
    void SetAlignment(const std::string& alignment);
    /**
     *  @brief Sets the alignment based on the value.
     *  @param alignment value to be set
     */
    void SetAlignment(const Alignments& alignment);
    /**
     *  @brief Gets the current alignment as a value
     *  @returns An enum value corresponding to the current alignment.
     */
    Alignments GetAlignment() const;
    /**
     *  @brief Gets the current alignment as a string.
     *  @returns A string corresponding to the current alignment.
     */
    std::string GetAlignmentString() const;

    bool operator==(const Alignment& other) const; ///< same alignment

    /**
     *  @brief Checks whether the current alignment is X_RIGHT.
     *  @returns true if right
     */
    bool IsRightAlignment() const;
    /**
     *  @brief Checks whether the current alignment is X_LEFT.
     *  @returns true if left
     */
    bool IsLeftAlignment() const;
    /**
     *  @brief Checks whether the current alignment is X_CENTRE or CENTRE.
     *  @returns true if centre column
     */
    bool IsCentreColumnAlignment() const;
    /**
     *  @brief Checks whether the current alignment is CENTRE_X or CENTRE.
     *  @returns true if centre row
     */
    bool IsCentreRowAlignment() const;
    /**
     *  @brief Checks whether the current alignment is BOTTOM_X.
     *  @returns true if bottom
     */
    bool IsBottomAlignment() const;
    /**
     *  @brief Checks whether the current alignment is TOP_X.
     *  @returns true if top
     */
    bool IsTopAlignment() const;

    /**
     *  @brief Gets x coordinate aligned according to current alignment.
     *  @details Left-column alignments return boxX unchanged.
     *  @param boxX x coordinate of the box
     *  @param contentWidth width of the object to align, for properly centring it
     *  @param boxWidth width of the space in which aligning is happening
     *  @returns content's x aligned to the current alignment
     *  @throws std::invalid_argument if contentWidth or boxWidth is negative
     */
    float GetAlignedX(float boxX, float contentWidth, float boxWidth) const;
    /**
     *  @brief Gets y coordinate aligned according to current alignment.
     *  @details Top-row alignments return boxY unchanged.
     *  @param boxY y coordinate of the box
     *  @param contentHeight height of the object to align, for properly centring it
     *  @param boxHeight height of the space in which aligning is happening
     *  @returns content's y aligned to the current alignment
     *  @throws std::invalid_argument if contentHeight or boxHeight is negative
     */
    float GetAlignedY(float boxY, float contentHeight, float boxHeight) const;

    /**
     *  @brief Places content within a box according to this alignment.
     *  @param boxX left edge of the box
     *  @param boxY top edge of the box
     *  @param boxWidth width of the box
     *  @param boxHeight height of the box
     *  @param contentWidth width of the thing being placed
     *  @param contentHeight height of the thing being placed
     *  @returns Top-left corner for the content.
     *  @throws std::invalid_argument if any width or height is negative
     */
    Vector2 GetAlignedXY(float boxX, float boxY, float boxWidth, float boxHeight,
                         float contentWidth, float contentHeight) const;

    /**
     *  @brief Gets alignment's name based on value.
     *  @details Returns only the 9 base values.
     *  @param alignment alignment value
     *  @returns string with the alignment's name
     *  @throws std::invalid_argument if the value is outside the enum
     */
    static std::string AlignmentToString(const Alignments& alignment);
    /**
     *  @brief Gets alignment based on a name.
     *  @details Ignores capitalisation. Accepts aliases and returns the base value they map to.
     *  @param alignment name of the alignment
     *  @returns Alignment
     *  @throws std::invalid_argument if the name is not a known alignment
     */
    static Alignments StringToAlignment(const std::string& alignment);

private:
    Alignments alignment = TOP_LEFT; ///< current alignment
};

}

#endif // CPPFX_ALIGNMENT_H
