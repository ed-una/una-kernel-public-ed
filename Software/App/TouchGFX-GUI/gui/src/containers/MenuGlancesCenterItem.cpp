#include <gui/containers/MenuGlancesCenterItem.hpp>
#include <gui/containers/GlanceOrbitFx.hpp>

MenuGlancesCenterItem::Meter MenuGlancesCenterItem::sMeter;

MenuGlancesCenterItem::MenuGlancesCenterItem()
{

}

void MenuGlancesCenterItem::initialize()
{
    MenuGlancesCenterItemBase::initialize();
}

void MenuGlancesCenterItem::setNotifications(uint32_t callsNum, uint32_t emailsNum, uint32_t msgNum)
{
    if (!contains(notification)) {
        add(notification);
    }

    notification.setVisible(true);
    notification.setCounters(callsNum, emailsNum, msgNum);
    notification.invalidate();
}

void MenuGlancesCenterItem::clearContent()
{
    removeAll();
    // The item's size now: the wheel sets it after initialize().
    mStartMark.setPosition(0, 0, getWidth(), getHeight());
    add(mStartMark);
}

void MenuGlancesCenterItem::endContent()
{
    if (contains(mEndMark)) {
        remove(mEndMark);
    }
    mEndMark.setPosition(0, 0, getWidth(), getHeight());
    add(mEndMark);
}

// The area a mark is given is what TouchGFX draws of the item in that pass,
// already cut to every container above it: the start mark checks it against
// the centre row, the end mark times the content drawn since.
void MenuGlancesCenterItem::Mark::draw(const touchgfx::Rect& area) const
{
    Meter& m = sMeter;
    if (!m.on || m.frame == 0 || m.frame > Meter::kFrames) {
        return;
    }
    const uint32_t now = GlanceOrbitFx::ticksNow();
    if (!mEnd) {
        touchgfx::Rect drawn = area;
        translateRectToAbsolute(drawn);
        if (!m.clip.includes(drawn)) {
            m.outside[m.frame]++;
        }
        m.startTicks = now;
        return;
    }
    m.us[m.frame] += GlanceOrbitFx::ticksToUs(now - m.startTicks);
    m.draws[m.frame]++;
    m.lastTicks = now;
}
