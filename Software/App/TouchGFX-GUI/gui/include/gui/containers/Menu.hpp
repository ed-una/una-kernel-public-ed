#ifndef MENU_HPP
#define MENU_HPP

#include <gui_generated/containers/MenuBase.hpp>

class Menu : public MenuBase
{
public:
    Menu();
    virtual ~Menu() {}

    virtual void initialize();

    static const uint16_t skMaxNumberOfItems = 30;

    virtual void invalidate();

    void setNumberOfItems(int16_t numberOfItems);
    int16_t getNumberOfItems();

    void setTitle(TypedTextId msgId);
    void showTitle(bool state);

    void setBackground(BitmapId iconId);
    void showBackground(bool state);

    // Show/hide the scrollable list parts (wheel + side bar + selection
    // background) so a screen can overlay its own content (e.g. a confirm /
    // result panel) while keeping the title and button hints in place.
    void showListContent(bool state);

    void setInfoMsg(TypedTextId msgId);
    void setInfoMsg(uint16_t count, TypedTextId msgId);
    // A message that is not in the text database; empty or null hides it.
    void setInfoMsg(const touchgfx::Unicode::UnicodeChar *msg);
    void setInfoMsgColor(touchgfx::colortype color);

    Buttons &getButtons();
    
    void selectNext();
    void selectPrev();
    void selectItem(int16_t itemIndex);
    // Jump to an item with no scroll animation, including single-item lists
    // (selectItem ignores those, which leaves the wheel scrolling in on entry).
    void snapToItem(int16_t itemIndex);
    uint16_t getSelectedItem();


    ScrollWheelWithSelectionStyle &getWheel();
    MenuItemSelected *getSelectedItem(int16_t itemIndex);
    MenuItemNotSelected *getNotSelectedItem(int16_t itemIndex);

protected:
    // Fill a row from its item, then fit its label and tip to where the row
    // is on the round screen (MenuItemSelected::fitToRow), so every menu gets
    // shrink-to-fit with no code of its own.
    virtual void wheelUpdateItem(MenuItemNotSelected &item, int16_t itemIndex) override;
    virtual void wheelUpdateCenterItem(MenuItemSelected &item, int16_t itemIndex) override;

    // Where the row @p slot rows from the selected one rests on screen.
    LabelFit::Place rowPlace(int16_t slot);
    // Where to fit an unselected row for: see Menu.cpp.
    LabelFit::Place otherRowPlace();

    touchgfx::Callback <Menu> mAnimationEndCb;
    void scrollWheelAnimationEndCb();

    MenuItemSelected mSelItems[skMaxNumberOfItems] { };
    MenuItemNotSelected mNotSelItems[skMaxNumberOfItems] { };
};

#endif // MENU_HPP
