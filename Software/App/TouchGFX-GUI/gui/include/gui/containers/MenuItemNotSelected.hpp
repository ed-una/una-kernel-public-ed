#ifndef MENUITEMNOTSELECTED_HPP
#define MENUITEMNOTSELECTED_HPP

#include <gui_generated/containers/MenuItemNotSelectedBase.hpp>
#include <gui/common/LabelFitFont.hpp>
#include <touchgfx/Unicode.hpp>

class MenuItemNotSelected : public MenuItemNotSelectedBase
{
public:
    MenuItemNotSelected();
    virtual ~MenuItemNotSelected() {}

    virtual void initialize();

    void config(TypedTextId msgId);
    void config(touchgfx::Unicode::UnicodeChar *msg);

    void configTip(TypedTextId msgId, TypedTextId msgIdTip);
    void configTip(TypedTextId msgId, touchgfx::Unicode::UnicodeChar *msgTip);

    void configIcon(BitmapId iconId, TypedTextId msgId);
    void configIcon(BitmapId iconId, touchgfx::Unicode::UnicodeChar *msg);

    void setMsgTypedTextId(TypedTextId msgIdType);
    void setTipTypedTextId(TypedTextId msgIdType);
    void setTipColor(touchgfx::colortype color);

    MenuItemNotSelected &operator=(const MenuItemNotSelected &other);

    /**
     * @brief Make the label and tip fit where this row is drawn, shortening
     *        either with "..." if it is too wide for the round screen there.
     *
     * These rows are already in the smallest menu font, so nothing shrinks.
     * Text that fits is left exactly as it is, and so is a label with a line
     * break in it. Changes only what this row draws; see
     * MenuItemSelected::fitToRow.
     *
     * @param  place: the row's screen position and the rows its wheel shows.
     */
    void fitToRow(const LabelFit::Place &place);

protected:

    enum ActiveStyle
    {
        STYLE_SIMPLE = 0,   // Center
        STYLE_TIP,          // Msg + tip
        STYLE_ICON,         // Icon + msg
    };

    ActiveStyle mStyle { };

    TypedTextId mMsgId = {TYPED_TEXT_INVALID};
    TypedTextId mMsgIdType = {TYPED_TEXT_INVALID};

    TypedTextId mMsgIdTip = {TYPED_TEXT_INVALID};
    TypedTextId mMsgIdTipType = {TYPED_TEXT_INVALID};
    touchgfx::colortype mTipColor {};

    BitmapId mIconId = {BITMAP_INVALID};

    void reset();
    void updStyle();
};

#endif // MENUITEMNOTSELECTED_HPP
