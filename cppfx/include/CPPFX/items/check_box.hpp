#ifndef CPPFX_CHECK_BOX_H
#define CPPFX_CHECK_BOX_H

#include <string>    // for string
#include <raylib.h>

#include "../base_item.hpp"
#include "../properties/alignment.hpp"
#include "../properties/border.hpp"
#include "../properties/font.hpp"
#include "../mixins/embedded.hpp"
#include "../mixins/persistent_state.hpp"
#include "../bases/text_item.hpp"

/**
 *  @file
 *  @brief Contains CheckBox and RadioButton.
 */

namespace CPPFX {

/**
 *  @class CheckBox
 *  @brief A turn on - turn off button.
 *  @details Width and height are the box's. Alignment sets which side of the box the label is on. Default alignment is RIGHT.
 *  With the label left or right, total width is width + label width + labelMargin + 2 * textMargin, plus borders.
 *  With the label above or below, total height is height + label height + labelMargin + 2 * textMargin, plus borders.
 *  With the label left or right, total height is the box's height plus clickBorder or the text's height + 2 * textMargin, whichever is greater, plus border.
 *  border goes around the box and the label, clickBorder around the box only. If text is empty, they both cover the same area. clickBorder is drawn on the top.
 *  The mark is drawn in colour, and pressedColour fills the box while pressed.
 *  RADIO is the exception: colour fills the circle and pressedColour is the dot.
 *  All alignments are merged into one of four cardinal directions: RIGHT, LEFT, ABOVE/TOP and BOTTOM.
 *  Merging goes by horizontal axis first, so TOP_LEFT becomes LEFT. CENTRE is a degenerate case and is treated as RIGHT alignment.
 *  @see PersistentState for onChange callback handling.
 *  @note Probably works best for equal width and height, but X and TICK should work correctly nonetheless at least.
 */
class CheckBox : public TextItem, public virtual PersistentState {
public:
    /**
     *  @brief Mark shown while pressed.
     */
    enum Shapes {
        X,
        TICK,
        O,
        RADIO,
        // aliases
        CROSS = X,
        CHECK = TICK,
        CIRCLE = O,
        MARU = O,
        GONGPYO = O
    };

    Border clickBorder{this, "clickBorder"}; ///< border solely around clickable area.
    Alignment alignment{this, "alignment"}; ///< which side of the box the label is on

    CheckBox() : Item("CheckBox", 50.0f, 50.0f), PersistentState("CheckBox", 50.0f, 50.0f), TextItem("CheckBox", 50.0f, 50.0f) {
                    alignment.SetAlignment(Alignment::RIGHT);
                    font.SetFontSize(height / 2.0f);
                    DoNotTruncate(); // perhaps a max width to which might truncate label?
                    DoNotExpandToTextAutomatically();
                }

    void DrawMyself() const override;
    void DoFocusAction(float dt) override; ///< switches the press and defocuses

    /**
     *  @brief Sets new shape
     *  @param shape a shape from the Shapes enum in CheckBox
     *  @throws std::invalid_argument if the parameter is outside the available list
     */
    virtual void SetShape(const CheckBox::Shapes& shape);
    /**
     *  @brief Sets new shape
     *  @param shape a string containing the name of the shape
     *  @throws std::invalid_argument if the parameter is outside the available list
     */
    virtual void SetShape(const std::string& shape);
    Shapes GetShape() const; ///< current shape
    std::string GetShapeString() const; ///< current shape's name, e.g. "TICK"

    /**
     *  @brief Sets the distance between the text and the box.
     *  @param value new value to be set to
     *  @throws std::invalid_argument if the new value is negative.
     */
    void SetLabelMargin(float value);
    float GetLabelMargin() const; ///< distance between the text and the box

    /**
     *  @brief Gets total width.
     *  @details Counts the label, clickBorder and border.
     *  @see Item::GetTotalWidth
     */
    float GetTotalWidth() const override;
    /**
     *  @brief Gets total height.
     *  @details Counts the label, clickBorder and border.
     *  @see Item::GetTotalHeight
     */
    float GetTotalHeight() const override;

    /** @details No-op - the label sits outside the box, so the box never grows to fit it. */
    void ExpandToText() override {}
    /** @details No-op - the label sits outside the box, so the box never resizes to fit it. */
    void FitToText() override {}
    using TextItem::Truncate;   // otherwise the override hides the other Truncate overloads
    /** @details Never cuts - the label sits outside the box, so there's no width to cut to. */
    std::string Truncate(const std::string& text, const CPPFX::Font& /*font*/, float /*maxWidth*/) const override { return text; }

    void GetProperties(std::vector<Property*>& out) override; ///< TextItem's, plus pressedColour, clickBorder, alignment

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

protected:
    /**
     *  @brief Where the parts around the box go.
     */
    struct Layout {
        ::Rectangle frame;              ///< what border goes around: box, label and margins
        ::Rectangle label;              ///< where the label is drawn
        Alignment::Alignments position; ///< side the label ended up on
    };

    float labelMargin = 10.0f; ///< distance between the box and the label
    Shapes shape = X; ///< mark shown while pressed

    Layout CalculateLayout() const; ///< layout maths shared by drawing and the totals

    Shapes StringToShape(const std::string& shape) const; ///< ignores capitalisation, accepts aliases; throws std::invalid_argument if the name is unknown
    std::string ShapeToString(const CheckBox::Shapes& shape) const; ///< throws std::invalid_argument if shape is outside the enum
};

/**
 *  @class RadioButton
 *  @brief Checkbox with default RADIO shape.
 *  @details Small convenience wrapper. For mutual exclusiveness, see RadioGroup.
 *  @see CheckBox
 */
class RadioButton : public CheckBox  {
public:
    RadioButton() : Item("CheckBox", 50.0f, 50.0f) {shape = RADIO;}
};

/**
 *  @class EmbeddedRadioButton
 *  @brief RadioButton made and placed by a RadioGroup.
 *  @details Still a checkbox, so its type is EmbeddedCheckBox.
 */
class EmbeddedRadioButton : public RadioButton, public virtual Embedded {
public:
    friend class RadioGroup;

    /// Only when focused
    void DoFocusAction(float dt) override {
        if (IsFocused()) RadioButton::DoFocusAction(dt);
    }

protected:
    /**
     *  @param owner composite this widget is part of
     *  @param id name of this part, used in error messages
     */
    explicit EmbeddedRadioButton(Item* owner = nullptr, const std::string& id = "") : Item("EmbeddedCheckBox", 50.0f, 50.0f), Embedded(owner) { ID = id; }
};

}

#endif // CPPFX_CHECK_BOX_H
