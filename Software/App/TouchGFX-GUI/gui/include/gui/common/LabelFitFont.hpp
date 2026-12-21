/**
 ******************************************************************************
 * @file    LabelFitFont.hpp
 * @brief   LabelFit for TouchGFX text widgets: measures a widget's text in its
 *          own font and works out what fits where the widget sits.
 ******************************************************************************
 */

#ifndef LABELFITFONT_HPP
#define LABELFITFONT_HPP

#include <gui/common/LabelFit.hpp>
#include <touchgfx/Font.hpp>
#include <touchgfx/TypedText.hpp>
#include <touchgfx/Unicode.hpp>
#include <touchgfx/widgets/TextArea.hpp>

namespace LabelFit
{

/**
 * @brief The width @p text is drawn at by a widget showing @p typed, whose
 *        text is a single wildcard ("<>").
 *
 * Measured through the typed text's own wildcard, as the widget draws it, and
 * not by handing @p text in as the format string: getStringWidth is variadic
 * and scans its format for wildcards, so an app name with a U+0002 in it
 * would have it read an argument that was never passed.
 */
inline int32_t textWidth(const touchgfx::TypedText &typed, const touchgfx::Unicode::UnicodeChar *text)
{
    const touchgfx::Font *font = typed.getFont();
    if (font == nullptr || text == nullptr) {
        return 0;
    }
    return font->getStringWidth(typed.getTextDirection(), typed.getText(), text);
}

/// Rows a line's letters cover, counted from the top of the line.
struct Ink
{
    int32_t top;
    int32_t bottom;  ///< One past the last row.
};

/**
 * @brief Which rows of its line @p text's letters cover in @p font.
 *
 * A letter's glyph says how far its top is above the baseline and how tall it
 * is, so a word with no descenders ("Time Format") stops at the baseline and
 * one with them ("Santo Domingo") goes below it. A line with no letters
 * covers no rows.
 */
inline Ink textInk(const touchgfx::Font *font, const touchgfx::Unicode::UnicodeChar *text)
{
    Ink ink = { 0, 0 };
    if (font == nullptr || text == nullptr) {
        return ink;
    }

    const int32_t baseline = font->getBaseline();
    bool any = false;
    for (; *text != 0; ++text) {
        const touchgfx::GlyphNode *glyph = font->getGlyph(*text);
        if (glyph == nullptr) {
            glyph = font->getGlyph(font->getFallbackChar());
        }
        if (glyph == nullptr || glyph->height() <= 0) {
            continue;
        }
        const int32_t top = baseline - glyph->top();
        const int32_t bottom = top + glyph->height();
        if (!any || top < ink.top) {
            ink.top = top;
        }
        if (!any || bottom > ink.bottom) {
            ink.bottom = bottom;
        }
        any = true;
    }
    return ink;
}

/// Where a widget is: the screen position of its parent, and the rows its
/// scroller lets be seen.
struct Place
{
    int32_t originX;
    int32_t originY;
    int32_t clipTop;
    int32_t clipBottom;  ///< One past the last row.
};

/**
 * @brief The widest text @p area could show on one line where it is, in the
 *        font and alignment it has now, with its letters where @p text puts
 *        them.
 */
inline int32_t availableWidth(const touchgfx::TextArea &area,
                              const touchgfx::Unicode::UnicodeChar *text, const Place &place)
{
    const touchgfx::TypedText typed = area.getTypedText();
    const Ink ink = textInk(typed.getFont(), text);
    const int32_t lineTop = place.originY + area.getY();
    const Box box = { place.originX + area.getX(), area.getWidth(),
                      area.getAlignment() == touchgfx::CENTER };
    return LabelFit::availableWidth(box, lineTop + ink.top, lineTop + ink.bottom,
                                    place.clipTop, place.clipBottom);
}

/// Whether @p text fits on one line in @p area where it is.
inline bool fits(const touchgfx::TextArea &area, const touchgfx::Unicode::UnicodeChar *text,
                 const Place &place)
{
    return textWidth(area.getTypedText(), text) <= availableWidth(area, text, place);
}

/**
 * @brief Shorten @p text, @p area's wildcard buffer of @p capacity
 *        characters, with "..." until it fits where @p area is.
 *
 * The rows a shortened text covers can only shrink (it has fewer letters), so
 * the width allowed for the full text is safe for any shorter one.
 */
inline bool ellipsizeToFit(const touchgfx::TextArea &area, touchgfx::Unicode::UnicodeChar *text,
                           uint16_t capacity, const Place &place)
{
    const touchgfx::TypedText typed = area.getTypedText();
    const int32_t maxWidth = availableWidth(area, text, place);
    return ellipsize(text, capacity, maxWidth,
                     [&typed](const touchgfx::Unicode::UnicodeChar *s) { return textWidth(typed, s); });
}

}  // namespace LabelFit

#endif  // LABELFITFONT_HPP
