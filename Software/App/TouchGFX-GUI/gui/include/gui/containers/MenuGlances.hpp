#ifndef MENUGLANCES_HPP
#define MENUGLANCES_HPP

#include <gui_generated/containers/MenuGlancesBase.hpp>
#include <touchgfx/widgets/canvas/Line.hpp>
#include <touchgfx/widgets/BoxWithBorder.hpp>
#include <gui/containers/GlanceOrbitFx.hpp>

#include "gui/common/GuiLogger.hpp"
#include "Components/Shared/GlanceEntry.hpp"
#include "Components/Shared/NothrowVec.hpp"


class MenuGlances : public MenuGlancesBase
{
public:
    MenuGlances();
    virtual ~MenuGlances();

    virtual void initialize();

    enum Id {
        NOTIFICATION = 0,
        COUNT
    };

    void setNotifications(uint32_t callsNum, uint32_t emailsNum, uint32_t msgsNum);

    /**
     * @brief   Show a new glance list without moving the user.
     * @details The wheel stays on the same item, matched by app, wherever the
     *          new list puts it, and only rows whose app came or went are
     *          rebuilt. A list that arrives during a scroll waits for it to
     *          end (applyPendingList()).
     */
    void updAppList(const App::GlanceListRef &list);

    /// Apply a list that arrived during a scroll, once the wheel has settled.
    /// Call every tick.
    void applyPendingList();

    /**
     * @brief   Select an item by identity (App::GlanceListOrder): a glance
     *          app's PID, or kNotifications.
     * @details If it is not listed yet, the first list that has it selects it,
     *          unless the user has moved by then.
     */
    void selectGlance(uint32_t id);

    /// The identity of the selected item, for selectGlance() on the next visit.
    uint32_t getSelectedGlance();


    int16_t getNumberOfItems();

    void selectNext();
    void selectPrev();
    void selectItem(int16_t itemIndex);

    /// Advance the scroll transition. Call every tick.
    void tickScrollFx();

    /// Step through the wheel (0), names gliding in the bands (7) and the
    /// same with the centre pushed (8), whatever Gui::Config::kGlancesScrollFx
    /// says. Simulator only, for comparing them.
    void cycleScrollFx();
    uint16_t getSelectedItem();

    bool isNotificationSelected();

    void selectNextLastActivity();


protected:
    virtual void wheelUpdateItem(MenuGlancesItem &item, int16_t itemIndex) override;
    virtual void wheelUpdateCenterItem(MenuGlancesCenterItem &item, int16_t itemIndex) override;

    void update();

    /// One press of L1 or L2: @p direction +1 next, -1 previous.
    void scrollBy(int8_t direction);

    /// A wheel animation or a scroll transition is under way: a new list
    /// waits for it (applyPendingList()).
    bool isScrolling() const;

    /// The names gliding in the bands (variants 7 and 8).
    GlanceOrbitFx mOrbitFx;

    /// Gui::Config::kGlancesScrollFx, or what the simulator's v key chose:
    /// 0 the wheel, 7 names gliding in the bands, 8 the same with the
    /// centre pushed.
    uint8_t mScrollVariant = 0;

    void setScrollVariant(uint8_t variant);
    /// 7 or 8: the wheel jumps and GlanceOrbitFx moves the names.
    bool isOrbitScroll() const;
    /// 8: the centre row pushes the old glance out as the new one comes in.
    bool isPushScroll() const;

    /**
     * @brief   The push (variant 8), from the wheel's own two centre items.
     * @details After the jump one of them shows the new glance at the top of
     *          the centre row's clip and the other, the wheel's spare, sits
     *          just outside it. The spare is given the old glance, and the
     *          two are moved together through the clip, easing out (33, 20,
     *          then 7 px of the 60 px row) over the same 3 frames as the
     *          names; on the settled frame they go
     *          back where the wheel had them and the spare gets back the row
     *          the wheel's list put in it. The glances' drawables are moved
     *          with their item, never copied, and the wheel's clip is what
     *          keeps every pixel of them inside the centre row.
     */
    struct Push {
        MenuGlancesCenterItem* in = nullptr;    ///< shows the new glance
        MenuGlancesCenterItem* out = nullptr;   ///< the spare, showing the old one
        int16_t inRestY = 0;                    ///< where the wheel had them
        int16_t outRestY = 0;
        int16_t fromRow = -1;                   ///< the old glance's row
        int8_t direction = 1;
        uint8_t step = 0;                       ///< 0 idle, else the step shown
    };
    Push mPush;

    /// The row the wheel's list last put in each of its two centre items,
    /// for giving the spare back its own after a push.
    int16_t mCentreRow[2] = { -1, -1 };

    /// Start a push from @p fromRow, once the wheel has jumped. Does nothing,
    /// the scroll then is variant 7's, if the centre items are not where a
    /// jump leaves them.
    void startPush(int16_t fromRow, int8_t direction);
    /// Place the two centre items for step @p step of the scroll.
    void layoutPush(uint8_t step);
    /// End a push at once, the wheel's centre as it was before it.
    void stopPush();

    /// The index of @p item among the wheel's centre items, or -1.
    int centreSlot(const MenuGlancesCenterItem& item);
    /// Show row @p itemIndex in @p item.
    void fillCentreItem(MenuGlancesCenterItem& item, int16_t itemIndex);

    /// Time what the centre items draw in each frame of the scroll that
    /// starts now (MenuGlancesCenterItem::Meter).
    void startCentreMeter();
    /// Once per tick, after the scroll has moved on: the frame drawn next.
    void advanceCentreMeter(bool orbitWasRunning);
    void stopCentreMeter();

    /// Press to data: the time from a press of L1 or L2 to the first frame
    /// whose centre shows the new glance's content, still (GlanceFx line). Measured where that frame draws the centre item.
    class DataProbe : public touchgfx::Widget
    {
    public:
        explicit DataProbe(const MenuGlances& owner) : mOwner(owner) {}
        virtual void draw(const touchgfx::Rect&) const override { mOwner.onCentreDrawn(); }
        virtual touchgfx::Rect getSolidRect() const override { return touchgfx::Rect(); }
    private:
        const MenuGlances& mOwner;
    };
    DataProbe mDataProbe{*this};

    struct PressToData {
        bool armed = false;         ///< a press waits for its data frame
        bool reportDue = false;     ///< shown: log at the next tick
        bool heldAtPress = false;   ///< the glance had content when pressed
        bool arrived = false;       ///< content came after the press
        int16_t row = -1;           ///< the item pressed to
        uint8_t variant = 0;
        uint32_t pressTicks = 0;
        uint32_t arrivedTicks = 0;
        uint32_t shownTicks = 0;
    };
    mutable PressToData mPress;

    /// The item at @p row has content to show: a glance whose app has sent
    /// controls (or whose last ones are kept), or Notifications.
    bool rowHasData(int16_t row) const;
    /// Called while a frame draws the centre item.
    void onCentreDrawn() const;
    /// A press of L1 or L2 has moved the selection to @p row.
    void armPressToData(int16_t row);
    /// Content may have come for the pressed item.
    void notePressData();
    /// Log a press whose data frame has been drawn.
    void reportPressToData();
    const char* rowName(int16_t row) const;

    /// The names of the rows a scroll from @p fromRow passes.
    void loadOrbitNames(int16_t fromRow);

    uint32_t mNotifCallsNum = 0;
    uint32_t mNotifEmailsNum = 0;
    uint32_t mNotifMsgsNum = 0;

    class TextDrawable : public touchgfx::TextAreaWithOneWildcard {
    public:
        touchgfx::Unicode::UnicodeChar buffer[GLANCE_TEXT_SIZE];

        TextDrawable(int16_t x, int16_t y, int16_t w, int16_t h, touchgfx::colortype newColor, const char* txt, const touchgfx::TypedText& t)
        {
            setWildcard(buffer);
            update(x, y, newColor, w, h, txt, t);
        }

        virtual ~TextDrawable()
        {}

        void update(int16_t x, int16_t y, int16_t w, int16_t h, touchgfx::colortype newColor, const char* txt, const touchgfx::TypedText& t) {
            setPosition(x, y, w, h);
            setColor(newColor);
            setLinespacing(0);
            Unicode::fromUTF8(reinterpret_cast<const uint8_t*>(txt), buffer, GLANCE_TEXT_SIZE);
            setTypedText(t);
            setVisible(true);
            invalidate();
        }
    };

    /// Draws straight from the kernel's copy of the pixels (the entry's
    /// GlancePixels), not from a copy of its own: it holds the entry it
    /// draws from, so the pixels cannot be freed while it shows them.
    class ImageDrawable : public touchgfx::Image {
    public:
        BitmapId id = BITMAP_INVALID;

        ImageDrawable(int16_t x, int16_t y, int16_t w, int16_t h, const uint8_t* pixels,
                      const App::GlanceEntryRef& owner)
        {
            create(x, y, w, h, pixels, owner);
        }

        virtual ~ImageDrawable()
        {
            destroy();
        }

        void update(int16_t x, int16_t y, int16_t w, int16_t h, const uint8_t* pixels,
                    const App::GlanceEntryRef& owner)
        {
            destroy();
            create(x, y, w, h, pixels, owner);
        }

        /// The same pixels, now also held by @p owner: hold that instead, so
        /// the entry before it can go.
        void setOwner(const App::GlanceEntryRef& owner)
        {
            mOwner = owner;
        }

        const uint8_t* getPixels() const
        {
            return mPixels;
        }

    private:
        void create(int16_t x, int16_t y, int16_t w, int16_t h, const uint8_t* pixels,
                    const App::GlanceEntryRef& owner)
        {
            mPixels = pixels;
            mOwner = owner;

            setPosition(x, y, w, h);

            id = Bitmap::dynamicBitmapCreateExternal(w, h, pixels, Bitmap::ABGR2222);
            setBitmap(Bitmap(id));
            setVisible(true);

            invalidate();
        }

        void destroy()
        {
            if (id != BITMAP_INVALID) {
                Bitmap::dynamicBitmapDelete(id);
                id = BITMAP_INVALID;
            }
            // The bitmap is gone before the pixels it drew from may go.
            mPixels = nullptr;
            mOwner.reset();
        }

        const uint8_t*      mPixels = nullptr;
        App::GlanceEntryRef mOwner;
    };

    class BoxDrawable : public touchgfx::BoxWithBorder {
    public:
        BoxDrawable(int16_t x, int16_t y, int16_t w, int16_t h, touchgfx::colortype color, touchgfx::colortype bgColor)
        {
            update(x, y, h, w, color, bgColor);
        }

        virtual ~BoxDrawable() {}

        void update(int16_t x, int16_t y, int16_t w, int16_t h, touchgfx::colortype color, touchgfx::colortype bgColor)
        {
            setPosition(x, y, w, h);
            setBorderColor(color);
            setBorderSize(1);
            setColor(bgColor);
            setVisible(true);
            invalidate();
        }
    };

    class LineDrawable : public touchgfx::Line {
    public:
        touchgfx::PainterABGR2222 painter;

        LineDrawable(int16_t x1, int16_t y1, int16_t x2, int16_t y2, touchgfx::colortype newColor)
        {
            setPainter(painter);
            update(x1, y1, x2, y2, newColor);
        }

        virtual ~LineDrawable() {}

        void update(int16_t x1, int16_t y1, int16_t x2, int16_t y2, touchgfx::colortype newColor)
        {
            setPosition(x1, y1, x2, y2);

            painter.setColor(newColor);
            setStart(x1, y1);
            setEnd(x2, y2);
            setLineWidth(1);
            setLineEndingStyle(touchgfx::Line::BUTT_CAP_ENDING);

            setVisible(true);
            invalidate();
        }
    };

    void applyList(const App::GlanceListRef &list);
    void clearGlanceControls();
    void updateGlanceControls(const App::GlanceList &list);

    /// One row of the wheel. No std::vector here: these grow with the glance
    /// list, and growth that fails must not reset the watch.
    struct DrawableGlanceData {
        struct ControlMapItem {
            Drawable* d;
            uint32_t id;
        };
        App::NothrowVec<ControlMapItem> controlMap;
        char altname[App::kNameLen]{};
        uint32_t pid = 0;   ///< the glance app's service PID, its identity
    };
    App::NothrowVec<DrawableGlanceData> mWidgetsPool;

    /// Make the rows follow @p list, by app. False, rows unchanged, if
    /// there was no memory for them.
    bool reconcileGlanceControls(const App::GlanceList *list);

    /// The list on screen, for finding an item's row by identity. It holds
    /// every entry the rows show.
    App::GlanceListRef mList;

    /// The newest list that arrived during a scroll (may be null: no glances).
    App::GlanceListRef mPendingList;
    bool mHasPendingList = false;

    /// An item to select as soon as a list has it (selectGlance()).
    static constexpr uint32_t kNoWantedId = 0xFFFFFFFFu;
    uint32_t mWantedId = kNoWantedId;


    Drawable* create(const GlanceControl_t& ctrl, const App::GlanceEntryRef& entry);
    void update(const GlanceControl_t& ctrl, Drawable* d, const App::GlanceEntryRef& entry);
    touchgfx::colortype GlanceColorToRGB(uint8_t color) const;
    const touchgfx::TypedText GlanceTextToTypedText(uint8_t font, uint8_t align) const;
};

#endif // MENUGLANCES_HPP
