// LabelFit: how wide a menu label can be where it sits on the round screen,
// and shortening one with "..." to a width. The menus measure text in their
// fonts and hand the numbers in; here a fake font gives every letter the same
// width, so the expected results can be worked out by hand.

#include <gui/common/LabelFit.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <string>

namespace {

using LabelFit::Box;

// Every character 10 px wide.
int32_t tenEach(const char *s)
{
    int32_t w = 0;
    for (; *s != 0; ++s) {
        w += 10;
    }
    return w;
}

// The selected row of a Menu: rows 87 to 219 of the screen.
constexpr int32_t kWheelTop = 87;
constexpr int32_t kWheelBottom = 219;

}  // namespace

TEST(LabelFit, IntegerSquareRootRoundsDown)
{
    EXPECT_EQ(LabelFit::isqrt(0), 0);
    EXPECT_EQ(LabelFit::isqrt(1), 1);
    EXPECT_EQ(LabelFit::isqrt(15), 3);
    EXPECT_EQ(LabelFit::isqrt(16), 4);
    EXPECT_EQ(LabelFit::isqrt(44100), 210);
    EXPECT_EQ(LabelFit::isqrt(44099), 209);
}

TEST(LabelFit, CentreRowMatchesTheOldCheck)
{
    // The time zone picker's old check: a SemiBold 30 line (38 rows) centred
    // in the selected row is 101 to 139, 19 from the centre at most, so it
    // fits text up to isqrt(4 * (105^2 - 19^2)) = 206 px.
    EXPECT_EQ(LabelFit::visibleWidth(101, 139), 206);
}

TEST(LabelFit, LinesFartherFromTheCentreGetLessWidth)
{
    const int32_t centre = LabelFit::visibleWidth(110, 130);
    const int32_t lower = LabelFit::visibleWidth(170, 190);
    const int32_t lowest = LabelFit::visibleWidth(200, 215);
    EXPECT_GT(centre, lower);
    EXPECT_GT(lower, lowest);
    EXPECT_GT(lowest, 0);
}

TEST(LabelFit, BelowTheArcsOnlyTheGlassLimits)
{
    // Rows 200-215 are below the arcs (which end at 194): the glass, radius
    // 119, is the limit. 95 from the centre: isqrt(4 * (119^2 - 95^2)).
    EXPECT_EQ(LabelFit::visibleWidth(200, 215), LabelFit::isqrt(4 * (119 * 119 - 95 * 95)));

    // Rows 180-200 run into the arcs, and their limit at row 194 (148) is
    // tighter than the glass's at row 200 (176).
    EXPECT_EQ(LabelFit::visibleWidth(180, 200), LabelFit::isqrt(4 * (105 * 105 - 74 * 74)));

    // Rows 180-215 too, but there the glass at row 215 (143) is tighter still.
    EXPECT_EQ(LabelFit::visibleWidth(180, 215), LabelFit::isqrt(4 * (119 * 119 - 95 * 95)));
}

TEST(LabelFit, LinesOutsideTheCircleGetNoWidth)
{
    EXPECT_EQ(LabelFit::visibleWidth(230, 240), 0);
    EXPECT_EQ(LabelFit::visibleWidth(0, 10), 0);
}

TEST(LabelFit, NoRowsMeansNoLimit)
{
    EXPECT_EQ(LabelFit::visibleWidth(150, 150), LabelFit::kNoLimit);

    // Letters wholly outside what the scroller shows: nothing is drawn.
    const Box box = { 0, 240, true };
    EXPECT_EQ(LabelFit::availableWidth(box, 10, 30, kWheelTop, kWheelBottom), LabelFit::kNoLimit);
}

TEST(LabelFit, ClipsTheLettersToTheScroller)
{
    // A tip whose descenders go past the wheel's bottom: only the rows the
    // wheel shows count.
    const Box box = { 0, 240, true };
    EXPECT_EQ(LabelFit::availableWidth(box, 200, 225, kWheelTop, kWheelBottom),
              LabelFit::visibleWidth(200, 219));
}

TEST(LabelFit, CentredBoxOffTheScreenCentreLosesTwiceItsOffset)
{
    // A toggle row's label: box 21 to 151, centred at 86, 34 left of the
    // screen's centre. Its right edge is 34 px closer to the circle's right
    // edge than the screen centre is, so 68 px are lost; and the box is
    // narrower than that anyway.
    const int32_t chord = LabelFit::visibleWidth(110, 130);
    const Box toggle = { 21, 130, true };
    EXPECT_EQ(LabelFit::availableWidth(toggle, 110, 130, kWheelTop, kWheelBottom), 130);

    const Box wide = { 0, 172, true };  // centred at 86 too
    EXPECT_EQ(LabelFit::availableWidth(wide, 110, 130, kWheelTop, kWheelBottom),
              chord - 68 < 172 ? chord - 68 : 172);
}

TEST(LabelFit, LeftAlignedTextRunsToTheCircleEdge)
{
    // The TRACK list's centre label starts at x 87.
    const int32_t chord = LabelFit::visibleWidth(110, 130);
    const Box box = { 87, 153, false };
    EXPECT_EQ(LabelFit::availableWidth(box, 110, 130, 47, 197), (240 + chord) / 2 - 87);
}

TEST(LabelFit, ShortTextIsLeftAlone)
{
    char text[32] = "Clock";
    EXPECT_FALSE(LabelFit::ellipsize(text, sizeof(text), 50, tenEach));
    EXPECT_EQ(std::string(text), "Clock");
}

TEST(LabelFit, LongTextEndsInDotsAndFits)
{
    char text[32] = "Dog Walking";  // 110 px
    EXPECT_TRUE(LabelFit::ellipsize(text, sizeof(text), 80, tenEach));
    EXPECT_EQ(std::string(text), "Dog W...");
    EXPECT_LE(tenEach(text), 80);
}

TEST(LabelFit, NoSpaceBeforeTheDots)
{
    char text[32] = "Dog Walking";
    EXPECT_TRUE(LabelFit::ellipsize(text, sizeof(text), 70, tenEach));
    EXPECT_EQ(std::string(text), "Dog...");
}

TEST(LabelFit, TooNarrowForEvenTheDotsLeavesNothing)
{
    char text[32] = "Dog Walking";
    EXPECT_TRUE(LabelFit::ellipsize(text, sizeof(text), 20, tenEach));
    EXPECT_EQ(std::string(text), "");
}

TEST(LabelFit, NeverWritesPastTheBuffer)
{
    // A full buffer inside a larger one: the dots have to fit inside the
    // eight it is given, terminator included, and the rest stays untouched.
    char buffer[12] = { 'A', 'B', 'C', 'D', 'E', 'F', 'G', 0, 'Z', 'Z', 'Z', 0 };
    EXPECT_TRUE(LabelFit::ellipsize(buffer, 8, 60, tenEach));
    EXPECT_EQ(std::string(buffer), "ABC...");
    EXPECT_EQ(std::string(buffer + 8), "ZZZ");
}

TEST(LabelFit, SpotsHandLaidOutLabels)
{
    EXPECT_TRUE(LabelFit::hasLineBreak("Msg. &\nCalls"));
    EXPECT_FALSE(LabelFit::hasLineBreak("Msg. & Calls"));
    EXPECT_FALSE(LabelFit::hasLineBreak(static_cast<const char *>(nullptr)));
}
