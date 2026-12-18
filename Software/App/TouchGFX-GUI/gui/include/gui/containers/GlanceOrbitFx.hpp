#ifndef GLANCEORBITFX_HPP
#define GLANCEORBITFX_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/hal/Types.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/TextAreaWithWildcard.hpp>
#include <touchgfx/widgets/Widget.hpp>
#include <touchgfx/Unicode.hpp>

#include <cstdint>

/**
 * @brief   The Glances scroll: names glide in the bands
 *          (Gui::Config::kGlancesScrollFx = 8, the default, with the push in
 *          the centre row, MenuGlances::Push; and 7, where the data snaps).
 * @details The wheel jumps straight to the new item, so its centre shows the
 *          new glance's content from the press frame. For the frames in
 *          between, this container covers the two name bands above and below
 *          the centre: black boxes hide the names the wheel drew there, and
 *          the glance names are laid out on top the way OrbitMenu lays out
 *          its rows, each from one fractional scroll position, its font and
 *          colour by its distance from the centre (OrbitTiers). On the frame
 *          the scroll settles it hides, and the wheel at rest shows the new
 *          names in the distance-1 tier (MenuGlancesItem::setOrbitStyle()),
 *          so nothing changes at the hand-over.
 *
 *          A name goes in the band holding its vertical centre and is cut
 *          at that band's edges; a name whose centre is in the centre row is
 *          not drawn, so a name never enters the centre and the separator
 *          lines never run through a word. The separator lines, the side
 *          arcs and the button marks are never covered.
 */
class GlanceOrbitFx : public touchgfx::Container
{
public:
    /// The wheel's area, in screen pixels, from right of the side bar to the
    /// screen's right edge. The bands sit inside it; the marks that time a
    /// frame's draw span it.
    static constexpr int16_t kX = 22;
    static constexpr int16_t kY = 41;
    static constexpr int16_t kWidth = 240 - kX;
    static constexpr int16_t kHeight = 158;

    /// Where the two name bands end on the right: short of the R1 and R2
    /// marks (x 206 on), which stay visible.
    static constexpr int16_t kBandRight = 197;

    /// Where the wheel puts a row: the selected item's top, the row pitch,
    /// and the name's horizontal extent (MenuGlancesItemBase).
    static constexpr int16_t kCentreRowTop = 90;
    static constexpr int16_t kRowPitch = 60;
    static constexpr int16_t kNameX = 35;
    static constexpr int16_t kNameW = 170;

    /// Names kept for one scroll: the outgoing item and three either side.
    static constexpr int8_t kReach = 3;
    static constexpr uint16_t kNameLen = 24;

    GlanceOrbitFx();

    /// Build the children. Call once, after setting the position.
    void initialize();

    /// Frames per scroll, settled frame included (OrbitMenu's animation
    /// steps).
    uint8_t getSteps() const { return kSteps; }

    /// The name of the item @p offset rows from the outgoing one (-kReach
    /// to kReach). Kept until the next scroll.
    void setName(int8_t offset, const touchgfx::Unicode::UnicodeChar* name);
    void setName(int8_t offset, const char* utf8);

    /// Start one scroll: +1 when the new item comes from below.
    void start(int8_t direction);

    /// End at once; the wheel under it shows the new item.
    void cancel();

    /// Once per frame, from the view's tick.
    void tick();

    bool isRunning() const { return mStep != 0; }

    /// 0 idle, else the in-between frame being drawn (1 to getSteps() - 1).
    uint8_t getStep() const { return mStep; }

    /// How far a scroll has gone at step @p step, 0 to 1: an ease-out
    /// (quadratic), fast then slow, 1 - (1 - s/n)^2. With 3 steps and the
    /// 60 px row pitch that is 33, 53, then 60 px (moves of 33, 20 and 7).
    /// The names here and the push in the centre row (MenuGlances) both use
    /// it, so they move together.
    static float progress(uint8_t step);

    /// Cycle counter on the watch, steady clock in the simulator, for the
    /// GlanceFx cost line.
    static uint32_t ticksNow();
    static uint32_t ticksToUs(uint32_t ticks);

private:
    // Marks drawn first and last, so the draw of everything between them
    // (boxes and names) can be timed whichever way TouchGFX walks the tree.
    class Mark : public touchgfx::Widget
    {
    public:
        explicit Mark(const GlanceOrbitFx& owner, bool end) : mOwner(owner), mEnd(end) {}
        virtual void draw(const touchgfx::Rect&) const override;
        virtual touchgfx::Rect getSolidRect() const override { return touchgfx::Rect(); }
    private:
        const GlanceOrbitFx& mOwner;
        bool mEnd;
    };

    /// 3 frames, 300 ms: the Track menu uses 4, but Glances is flicked
    /// through more.
    static constexpr uint8_t kSteps = 3;
    static constexpr int kRows = 4;     ///< at most four names in a band at once

    /// One name band: a black background and the names in it, clipped to it.
    struct Region {
        touchgfx::Container clip;       ///< its children are clipped to it
        touchgfx::Box background;
        touchgfx::TextAreaWithOneWildcard rows[kRows];
        touchgfx::Rect screen;          ///< where it is, in screen pixels
    };
    enum { kTop = 0, kBottom = 1, kRegions = 2, kNone = -1 };

    /// Where a band gives way to the centre row, in screen y: the middle rows
    /// of the two separator lines.
    static constexpr int16_t kSplitTop = 80;
    static constexpr int16_t kSplitBottom = 160;

    /// The band holding screen row @p centreY, or kNone for the centre row.
    static int regionOf(int16_t centreY);

    void layout();
    void logCost() const;

    /// Mark the two bands for redraw. Call while still visible.
    void invalidateDrawn() const;

    Mark mStart;
    Region mRegions[kRegions];
    Mark mEnd;

    /// Not on screen: sizes a name in a tier's font before it is placed.
    touchgfx::TextAreaWithOneWildcard mMeasure;

    touchgfx::Unicode::UnicodeChar mNames[2 * kReach + 1][kNameLen] = {};

    uint8_t mStep = 0;
    int8_t mDirection = 1;

    mutable uint8_t mDrawnStep = 0;
    mutable uint32_t mMarkTicks = 0;
    mutable uint32_t mStepUs[kSteps] = {};
};

#endif // GLANCEORBITFX_HPP
