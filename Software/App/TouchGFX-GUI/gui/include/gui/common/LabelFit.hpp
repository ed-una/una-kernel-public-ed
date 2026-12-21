/**
 ******************************************************************************
 * @file    LabelFit.hpp
 * @brief   How wide a line of text can be where it sits on the round screen,
 *          and shortening text with "..." to a width.
 *
 * Plain C++ with no TouchGFX in it, so the host tests can run it. The menus
 * measure text with LabelFitFont.hpp and hand the numbers in here.
 ******************************************************************************
 */

#ifndef LABELFIT_HPP
#define LABELFIT_HPP

#include <cstddef>
#include <cstdint>

namespace LabelFit
{

/// The screen's centre: the display is 240 x 240 and the glass is round.
constexpr int32_t kCentreX = 120;
constexpr int32_t kCentreY = 120;

/// The side arcs (the scroll bar on the left, the button hints on the right)
/// are drawn at radius 112 with a line 8.5 wide, so their inner edge is at
/// 107.75. Less 2 px for the anti-aliased edges of the letters and the arc.
constexpr int32_t kArcRadius = 105;

/// The arcs run from y 46 to y 194 (the scroll bar's arc spans 232 to 308
/// degrees; measured on the watch). Outside that band nothing is drawn at the
/// sides and only the glass limits a line.
constexpr int32_t kArcTopY = 46;
constexpr int32_t kArcBottomY = 194;

/// The glass: radius 120, less 1 px for the letters' anti-aliased edges.
constexpr int32_t kGlassRadius = 119;

/// What availableWidth() returns for a line with no visible rows: nothing of
/// it is drawn, so any width does.
constexpr int32_t kNoLimit = 0x7FFF;

/// Integer square root, rounded down.
inline int32_t isqrt(int32_t n)
{
    if (n <= 0) {
        return 0;
    }
    int32_t r = 0;
    int32_t bit = 1 << 30;
    while (bit > n) {
        bit >>= 2;
    }
    while (bit != 0) {
        if (n >= r + bit) {
            n -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return r;
}

/**
 * @brief The width of the circle of radius @p radius at the line's edge
 *        farthest from the screen's centre, doubled and rounded down: the
 *        widest line, centred on the screen, that fits between @p top and
 *        @p bottom.
 *
 * Centred text of width w reaches w / 2 from the centre line; at height d the
 * circle reaches sqrt(R^2 - d^2). So w fits when w^2 <= 4 * (R^2 - d^2), and
 * the widest whole w is isqrt(4 * (R^2 - d^2)).
 */
inline int32_t chordWidth(int32_t top, int32_t bottom, int32_t radius)
{
    const int32_t dTop = top > kCentreY ? top - kCentreY : kCentreY - top;
    const int32_t dBottom = bottom > kCentreY ? bottom - kCentreY : kCentreY - bottom;
    const int32_t d = dTop > dBottom ? dTop : dBottom;
    if (d >= radius) {
        return 0;
    }
    return isqrt(4 * (radius * radius - d * d));
}

/**
 * @brief The widest line, centred on the screen, whose drawn rows
 *        [top, bottom) are all visible: inside the glass, and inside the
 *        arcs where the arcs are.
 * @retval kNoLimit if there are no rows (top >= bottom).
 */
inline int32_t visibleWidth(int32_t top, int32_t bottom)
{
    if (top >= bottom) {
        return kNoLimit;
    }

    int32_t width = chordWidth(top, bottom, kGlassRadius);

    const int32_t arcTop = top > kArcTopY ? top : kArcTopY;
    const int32_t arcBottom = bottom < kArcBottomY ? bottom : kArcBottomY;
    if (arcTop < arcBottom) {
        const int32_t arcs = chordWidth(arcTop, arcBottom, kArcRadius);
        if (arcs < width) {
            width = arcs;
        }
    }

    return width;
}

/// A text widget, in screen coordinates.
struct Box
{
    int32_t x;        ///< Left edge.
    int32_t width;
    bool    centred;  ///< Centre-aligned; otherwise left-aligned.
};

/**
 * @brief The widest text that fits in @p box and stays visible, given which
 *        screen rows its letters cover.
 *
 * @param  box        The widget the text is drawn in. Text never goes past it.
 * @param  inkTop     First screen row the letters cover.
 * @param  inkBottom  One past the last.
 * @param  clipTop    First row the text can be seen in (its scroller's top).
 * @param  clipBottom One past the last.
 */
inline int32_t availableWidth(const Box &box, int32_t inkTop, int32_t inkBottom,
                              int32_t clipTop, int32_t clipBottom)
{
    const int32_t top = inkTop > clipTop ? inkTop : clipTop;
    const int32_t bottom = inkBottom < clipBottom ? inkBottom : clipBottom;
    const int32_t chord = visibleWidth(top, bottom);
    if (chord == kNoLimit) {
        return kNoLimit;
    }

    int32_t width;
    if (box.centred) {
        // Text centred at cx loses twice its distance from the screen's
        // centre. 2 * cx keeps a box of odd width exact.
        const int32_t cx2 = 2 * box.x + box.width;
        const int32_t off2 = cx2 > 2 * kCentreX ? cx2 - 2 * kCentreX : 2 * kCentreX - cx2;
        width = chord - off2;
    } else {
        // Left-aligned text runs right from box.x to the circle's right edge.
        width = (2 * kCentreX + chord) / 2 - box.x;
    }

    if (width > box.width) {
        width = box.width;
    }
    return width < 0 ? 0 : width;
}

/// Whether @p text has a line break: such a label was laid out by hand.
template <typename CharT>
inline bool hasLineBreak(const CharT *text)
{
    for (; text != nullptr && *text != 0; ++text) {
        if (*text == '\n') {
            return true;
        }
    }
    return false;
}

/**
 * @brief Shorten @p text in place so it is at most @p maxWidth wide, ending
 *        it with "..." (three full stops: every font has them).
 *
 * Keeps as much of the start as fits, and drops spaces before the dots.
 * Text that already fits is left alone. If not even "..." fits, the text
 * becomes empty.
 *
 * @param  text      Zero-terminated; rewritten in place.
 * @param  capacity  The buffer's size in characters, terminator included.
 * @param  maxWidth  The widest it may be, in pixels.
 * @param  widthOf   Callable taking (const CharT *) and returning its width.
 * @retval Whether the text was changed.
 */
template <typename CharT, typename WidthFn>
bool ellipsize(CharT *text, size_t capacity, int32_t maxWidth, WidthFn widthOf)
{
    if (text == nullptr || capacity == 0 || static_cast<int32_t>(widthOf(text)) <= maxWidth) {
        return false;
    }

    size_t length = 0;
    while (length < capacity && text[length] != 0) {
        ++length;
    }
    if (length == capacity) {
        // Not terminated: treat the last slot as the terminator.
        length = capacity - 1;
    }

    // Longest start that fits with "..." after it.
    for (size_t keep = length; ; --keep) {
        size_t n = keep;
        while (n > 0 && text[n - 1] == ' ') {
            --n;
        }
        if (n + 3 < capacity) {
            const CharT saved[4] = { text[n], text[n + 1], text[n + 2], text[n + 3] };
            text[n] = '.';
            text[n + 1] = '.';
            text[n + 2] = '.';
            text[n + 3] = 0;
            if (static_cast<int32_t>(widthOf(text)) <= maxWidth) {
                return true;
            }
            text[n] = saved[0];
            text[n + 1] = saved[1];
            text[n + 2] = saved[2];
            text[n + 3] = saved[3];
        }
        if (keep == 0) {
            break;
        }
    }

    text[0] = 0;
    return true;
}

}  // namespace LabelFit

#endif  // LABELFIT_HPP
