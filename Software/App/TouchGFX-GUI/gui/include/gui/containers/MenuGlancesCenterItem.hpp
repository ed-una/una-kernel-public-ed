#ifndef MENUGLANCESCENTERITEM_HPP
#define MENUGLANCESCENTERITEM_HPP

#include <gui_generated/containers/MenuGlancesCenterItemBase.hpp>
#include <touchgfx/widgets/Widget.hpp>

#include <cstdint>

class MenuGlancesCenterItem : public MenuGlancesCenterItemBase
{
public:
    MenuGlancesCenterItem();
    virtual ~MenuGlancesCenterItem() {}

    virtual void initialize();

    // Drawable cannot be added to two containers at the same time.
    // When there are no other items in the menu except Notifications,
    // the Drawable Notifications must be added to two items at the
    // same time, so we add it to each CenterItem instead of setting
    // it externally.
    void setNotifications(uint32_t callsNum, uint32_t emailsNum, uint32_t msgNum);

    /// Empty the item, but for the mark that starts the timing of its draw.
    /// Add the content after it, then call endContent().
    void clearContent();

    /// The mark that ends the timing of its draw, after all the content.
    void endContent();

    /// What the wheel's centre items drew during one Glances scroll, frame
    /// by frame (GlanceFx line), for comparing scroll variants. Filled by
    /// the marks either side of each item's content, which TouchGFX draws
    /// first and last within the item, for every area it redraws there.
    struct Meter {
        static constexpr uint8_t kFrames = 3;   ///< press frame, between, settled
        bool on = false;
        uint8_t frame = 0;                      ///< 1 to kFrames while on
        touchgfx::Rect clip;                    ///< the centre row, in screen pixels
        uint32_t pressTicks = 0;
        uint32_t startTicks = 0;
        uint32_t lastTicks = 0;                 ///< the end of the last centre draw
        uint32_t us[kFrames + 1] = {};          ///< CPU time drawing the centre items
        uint16_t draws[kFrames + 1] = {};       ///< areas drawn
        uint16_t outside[kFrames + 1] = {};     ///< areas drawn outside clip
    };
    static Meter sMeter;

protected:
    class Mark : public touchgfx::Widget
    {
    public:
        explicit Mark(bool end) : mEnd(end) {}
        virtual void draw(const touchgfx::Rect& area) const override;
        virtual touchgfx::Rect getSolidRect() const override { return touchgfx::Rect(); }
    private:
        bool mEnd;
    };
    Mark mStartMark{false};
    Mark mEndMark{true};
};

#endif // MENUGLANCESCENTERITEM_HPP
