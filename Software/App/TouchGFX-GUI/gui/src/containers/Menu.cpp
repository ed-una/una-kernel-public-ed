#include <gui/containers/Menu.hpp>

Menu::Menu() : 
    mAnimationEndCb(this, &Menu::scrollWheelAnimationEndCb)
{
    
}

void Menu::initialize()
{
    MenuBase::initialize();

    // Default buttons state
    buttons.setL1(Buttons::NONE);
    buttons.setL2(Buttons::NONE);
    buttons.setR1(Buttons::AMBER);
    buttons.setR2(Buttons::WHITE);

    for (int i = 0; i < skMaxNumberOfItems; i++) {
        mSelItems[i].initialize();
        mNotSelItems[i].initialize();
    }

    wheel.setAnimationEndedCallback(mAnimationEndCb);
}

void Menu::invalidate()
{
    for (int i = 0; i < wheel.getNumberOfItems(); i++) {
        wheel.itemChanged(i);
    }
    wheel.invalidate();
}

void Menu::setNumberOfItems(int16_t numberOfItems)
{
    if (numberOfItems <= skMaxNumberOfItems) {
        // A circular wheel repeats items to fill the slots above/below the
        // centre; with a single item that renders as duplicate entries. Only
        // wrap when there is more than one item.
        wheel.setCircular(numberOfItems > 1);
        wheel.setNumberOfItems(numberOfItems);
        sideBar.setCount(numberOfItems);
    }
}

int16_t Menu::getNumberOfItems()
{
    return wheel.getNumberOfItems();
}

void Menu::setTitle(TypedTextId msgId)
{
    title.set(msgId);
}

void Menu::showTitle(bool state)
{
    title.setVisible(state);
    title.invalidate();
}

void Menu::setBackground(BitmapId iconId)
{
    backgroung.setBitmap(touchgfx::Bitmap(iconId));
    backgroung.invalidate();
}

void Menu::showBackground(bool state)
{
    backgroung.setVisible(state);
    backgroung.invalidate();
}

void Menu::showListContent(bool state)
{
    wheel.setVisible(state);
    sideBar.setVisible(state);
    backgroung.setVisible(state);
    wheel.invalidate();
    sideBar.invalidate();
    backgroung.invalidate();
}

void Menu::setInfoMsg(TypedTextId msgId)
{
    if (msgId != TYPED_TEXT_INVALID) {
        Unicode::snprintf(infoBuffer, INFO_SIZE, "%s", touchgfx::TypedText(msgId).getText());
        info.setVisible(true);
    } else { 
        info.setVisible(false);
    }
    info.invalidate();
}

void Menu::setInfoMsg(uint16_t count, TypedTextId msgId)
{
    Unicode::snprintf(infoBuffer, INFO_SIZE, "%u %s", count, touchgfx::TypedText(msgId).getText());
    info.setVisible(true);
    info.invalidate();
}

void Menu::setInfoMsg(const touchgfx::Unicode::UnicodeChar *msg)
{
    if (msg != nullptr && msg[0] != 0) {
        Unicode::snprintf(infoBuffer, INFO_SIZE, "%s", msg);
        info.setVisible(true);
    } else {
        info.setVisible(false);
    }
    info.invalidate();
}

void Menu::setInfoMsgColor(touchgfx::colortype color)
{
    info.setColor(color);
    info.invalidate();
}

Buttons &Menu::getButtons()
{
    return buttons;
}

void Menu::selectNext()
{
    if (wheel.getNumberOfItems() <= 1) {
        return;
    }

    int16_t p = wheel.getSelectedItem() + 1;
    wheel.animateToItem(p, Gui::Config::kMenuAnimationSteps);
    sideBar.animateToId(p, Gui::Config::kMenuAnimationSteps);
}

void Menu::selectPrev()
{
    if (wheel.getNumberOfItems() <= 1) {
        return;
    }

    int16_t p = wheel.getSelectedItem() - 1;
    wheel.animateToItem(p, Gui::Config::kMenuAnimationSteps);
    sideBar.animateToId(p, Gui::Config::kMenuAnimationSteps);
}

void Menu::selectItem(int16_t itemIndex)
{
    if (wheel.getNumberOfItems() <= 1) {
        return;
    }

    wheel.animateToItem(itemIndex, 0);
    sideBar.setActiveId(wheel.getSelectedItem());
}

void Menu::snapToItem(int16_t itemIndex)
{
    wheel.animateToItem(itemIndex, 0);   // 0 steps = instant, no scroll-in
    sideBar.setActiveId(wheel.getSelectedItem());
}

uint16_t Menu::getSelectedItem()
{
    return wheel.getSelectedItem();
}

ScrollWheelWithSelectionStyle &Menu::getWheel()
{
    return wheel;
}

MenuItemSelected *Menu::getSelectedItem(int16_t itemIndex)
{
    if (itemIndex < skMaxNumberOfItems) {
        return &mSelItems[itemIndex];
    }

    return nullptr;
}

MenuItemNotSelected *Menu::getNotSelectedItem(int16_t itemIndex)
{
    if (itemIndex < skMaxNumberOfItems) {
        return &mNotSelItems[itemIndex];
    }

    return nullptr;
}

LabelFit::Place Menu::rowPlace(int16_t slot)
{
    // The wheel's own rows: it clips what it draws to them.
    const touchgfx::Rect menu = getAbsoluteRect();
    const int32_t wheelTop = menu.y + wheel.getY();
    const int32_t wheelBottom = wheelTop + wheel.getHeight();

    // Rows rest a whole item apart, the selected one at the selected offset.
    const int32_t spacing = wheel.getDrawableSize() + 2 * wheel.getDrawableMargin();
    const int32_t selectedY = wheelTop + wheel.getSelectedItemOffset();

    const LabelFit::Place place = { menu.x + wheel.getX(), selectedY + slot * spacing,
                                    wheelTop, wheelBottom };
    return place;
}

LabelFit::Place Menu::otherRowPlace()
{
    // An unselected row can come to rest in any slot the wheel shows, and
    // which one is not known when it is filled, so it is fitted for the
    // narrowest: the slot farthest from the screen's centre of those the wheel
    // shows in full. With the wheel as it is, that is the one below the
    // selected row, the only one.
    const int32_t spacing = wheel.getDrawableSize() + 2 * wheel.getDrawableMargin();
    LabelFit::Place best = rowPlace(1);
    int32_t bestDistance = -1;

    for (int16_t slot = -3; slot <= 3; ++slot) {
        if (slot == 0) {
            continue;
        }
        const LabelFit::Place p = rowPlace(slot);
        if (p.originY < p.clipTop || p.originY + spacing > p.clipBottom) {
            continue;  // not shown in full
        }
        const int32_t mid = p.originY + spacing / 2 - LabelFit::kCentreY;
        const int32_t distance = mid < 0 ? -mid : mid;
        if (distance > bestDistance) {
            best = p;
            bestDistance = distance;
        }
    }

    return best;
}

void Menu::wheelUpdateItem(MenuItemNotSelected &item, int16_t itemIndex)
{
    item = mNotSelItems[itemIndex];
    item.fitToRow(otherRowPlace());
}

void Menu::wheelUpdateCenterItem(MenuItemSelected &item, int16_t itemIndex)
{
    item = mSelItems[itemIndex];
    item.fitToRow(rowPlace(0));
}

void Menu::scrollWheelAnimationEndCb()
{

}
