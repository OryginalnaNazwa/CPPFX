#ifndef CPPFX_LABEL_H
#define CPPFX_LABEL_H

#include <string>    // for string
#include <raylib.h>

#include "../base_item.hpp"
#include "../properties/alignment.hpp"
#include "../bases/text_item.hpp"

/**
 *  @file
 *  @brief Contains Label.
 */

namespace CPPFX {

/**
 *  @class Label
 *  @brief A simple text displayer.
 *  @details Displays the text. Position is based on alignment. Default alignment is CENTRE. Has border. By default doesn't consume clicks.
 */
class Label : public TextItem {
public:
    void GetProperties(std::vector<Property*>& out) override; ///< TextItem's, plus alignment


    Alignment alignment{this, "alignment"}; ///< where the text is placed, CENTRE by default

    Label() : Item("Label"), TextItem("Label") {alignment.SetAlignment(Alignment::CENTRE); colour.SetColour(BLANK); LetClicksThrough();}

    /**
     *  @brief Draws a rectangle and text in it.
     */
    void DrawMyself() const override;
    /**
     *  @brief Defocuses immediately.
     */
    void DoFocusAction(float dt) override;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

};

}

#endif // CPPFX_LABEL_H
