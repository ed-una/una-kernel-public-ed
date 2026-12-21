#ifndef MENUITEMSELECTED_HPP
#define MENUITEMSELECTED_HPP

#include <gui_generated/containers/MenuItemSelectedBase.hpp>
#include <gui/common/LabelFitFont.hpp>
#include <touchgfx/Unicode.hpp>

class MenuItemSelected : public MenuItemSelectedBase
{
public:
    MenuItemSelected();
    virtual ~MenuItemSelected();

    virtual void initialize();

    void config(TypedTextId msgId);
    void config(touchgfx::Unicode::UnicodeChar *msg);

    void configToggle(TypedTextId msgId);
    void configToggle(touchgfx::Unicode::UnicodeChar *msg);

    void configTip(TypedTextId msgIdLeft, TypedTextId msgIdRight);
    void configTip(TypedTextId msgId, touchgfx::Unicode::UnicodeChar *msgTip);

    void configIcon(BitmapId iconId, TypedTextId msgId);
    void configIcon(BitmapId iconId, touchgfx::Unicode::UnicodeChar *msg);

    void configIcon(const uint8_t *pExtIcon, touchgfx::Unicode::UnicodeChar *msg);

    void setMsgTypedTextId(TypedTextId msgIdType);
    void setTipTypedTextId(TypedTextId msgIdType);

    void setToggle(bool state);
    bool getToggle();

    MenuItemSelected &operator=(const MenuItemSelected &other);

    /**
     * @brief Make the label and tip fit where this row is drawn.
     *
     * A label too wide for the round screen there drops from SemiBold 30 to
     * SemiBold 25, and is shortened with "..." if it is still too wide (or
     * was already in a smaller font). A tip too wide is shortened with "...".
     * Text that fits is left exactly as it is, and so is a label with a line
     * break in it, which was laid out by hand. Changes only what this row
     * draws: the label it was configured with is untouched, and the next
     * copy (operator=) brings it back in full.
     *
     * @param  place: the row's screen position and the rows its wheel shows.
     */
    void fitToRow(const LabelFit::Place &place);

protected:
    enum ActiveStyle
    {
        STYLE_SIMPLE = 0,   // Center
        STYLE_TOGGLE,       // Text + toggle
        STYLE_TIP,          // Msg + tip
        STYLE_ICON,         // Icon + msg
        STYLE_ICON_EXT,     // External Icon + msg
    };

    ActiveStyle mStyle { };

    TypedTextId mMsgId = {TYPED_TEXT_INVALID};
    TypedTextId mMsgIdType = {TYPED_TEXT_INVALID};

    TypedTextId mMsgIdTip = {TYPED_TEXT_INVALID};
    TypedTextId mMsgIdTipType = {TYPED_TEXT_INVALID};

    BitmapId mIconId = {BITMAP_INVALID};
    const uint8_t *mpExtIcon {};
    BitmapId mDynamicIconId = {BITMAP_INVALID};

    void reset();
    void alignTextY(TextArea &t) const;
    void updStyle();

};

#endif // MENUITEMSELECTED_HPP
