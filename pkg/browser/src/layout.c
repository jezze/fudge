#include <fudge.h>
#include "html.h"
#include "css.h"
#include <font.h>
#include "font.h"
#include "layout.h"

#define COLUMNS                         16
#define FLEXLINES                       64
#define FLOWDEFERRED                    8
#define MEASUREDEPTH                    8
#define MEASUREWIDTH                    8192
#define NONE                            0xFFFFFFFF
#define FLOW_NORMAL                     0
#define FLOW_FLEXROW                    1
#define LINE_CENTER                     4
#define FLOW_FLEXCOLUMN                 2
#define LABELSIZE                       128
#define MARKERSIZE                      24
#define ALPHADIGITS                     8
#define ROMANS                          13
#define SCROLLBARWIDTH                  15
#define ELLIPSIS                        "\xe2\x80\xa6"
#define CHECKBOXSIZE                    13

struct flow
{

    unsigned int wrapline;
    int boxleft;
    int boxright;
    int left;
    int right;
    int x;
    int y;
    int pending;
    unsigned int itemstart;
    unsigned int space;
    unsigned int node;
    unsigned int type;
    unsigned int collapsed;
    unsigned int cleared;
    unsigned int deferred[FLOWDEFERRED];
    unsigned int deferredcount;

};

struct metrics
{

    struct font_choice choice;
    int glyphheight;
    int glyphascent;
    int ascent;
    int descent;
    int space;
    int spacing;
    unsigned int casing;

};

struct text
{

    unsigned int node;
    struct metrics metrics;
    char *data;
    unsigned int open;
    unsigned int wrap;
    unsigned int breaking;
    unsigned int collapse;

};

struct columns
{

    int widths[COLUMNS];
    unsigned int count;
    int spacing;
    unsigned int collapse;
    int overlap;
    int shared;

};

struct cell
{

    unsigned int node;
    unsigned int fragmentstart;
    unsigned int fragmentend;
    int height;
    int natural;
    int margins;

};

struct band
{

    int left;
    int right;
    int below;

};

struct area
{

    int x;
    int y;
    int w;
    int h;

};

struct label
{

    char text[LABELSIZE];
    unsigned int length;
    unsigned int placeholder;

};

static unsigned int romanvalues[ROMANS] = {1000, 900, 500, 400, 100, 90, 50, 40, 10, 9, 5, 4, 1};
static char *romannames[ROMANS] = {"m", "cm", "d", "cd", "c", "xc", "l", "xl", "x", "ix", "v", "iv", "i"};

static int layoutblock(struct layout *layout, unsigned int node, int x, int top, int availw);
static void layoutnode(struct layout *layout, struct flow *flow, unsigned int node);
static unsigned int isroot(struct layout *layout, unsigned int node);
static int leadingmargin(struct layout *layout, unsigned int node, int availw);
static void translate(struct layout *layout, unsigned int node, unsigned int fragmentstart, unsigned int fragmentend, int dx, int dy, unsigned int self);
static void placefloat(struct layout *layout, struct flow *flow, unsigned int node);
static int flexbaseline(struct layout *layout, unsigned int node, unsigned int fragmentstart);
static unsigned int iswebkitcentered(struct layout *layout, unsigned int node);
static int measuremin(struct layout *layout, unsigned int node);
static int resolveheight(struct layout *layout, unsigned int node, struct css_length *length, int availw);

static struct css_style *getstyle(struct layout *layout, unsigned int node)
{

    return &layout->styles[node];

}

static struct html_node *getnode(struct layout *layout, unsigned int node)
{

    return &layout->document->nodes[node];

}

static int max(int a, int b)
{

    return (a > b) ? a : b;

}

static int min(int a, int b)
{

    return (a < b) ? a : b;

}

static int half(int value)
{

    return (value >= 0) ? (value + 1) / 2 : value / 2;

}

static int percentof(int base, int value)
{

    int magnitude = (value < 0) ? -value : value;
    int high = base * (magnitude / 100);
    int low = base * (magnitude % 100);
    int result;

    if (base < 0)
        return -percentof(-base, value);

    result = (high + (low + 50) / 100 + 500) / 1000;

    return (value < 0) ? -result : result;

}

static int limit(struct css_length *length, int value)
{

    if ((length->limits & CSS_LIMIT_HIGH) && value > length->high)
        value = length->high;

    if ((length->limits & CSS_LIMIT_LOW) && value < length->low)
        value = length->low;

    return value;

}

static int resolve(struct css_length *length, int base)
{

    switch (length->unit)
    {

    case CSS_UNIT_PX:
        return length->value;

    case CSS_UNIT_PERCENT:
        return limit(length, percentof(base, length->value) + length->offset);

    }

    return 0;

}

static int getcolumngap(struct css_style *style, int basis)
{

    return (style->columngapsize.unit == CSS_UNIT_PERCENT) ? max(resolve(&style->columngapsize, basis), 0) : style->columngap;

}

static int getrowgap(struct css_style *style, int basis)
{

    return (style->rowgapsize.unit == CSS_UNIT_PERCENT) ? max(resolve(&style->rowgapsize, max(basis, 0)), 0) : style->rowgap;

}

static unsigned int isspace(char c)
{

    return c == ' ' || c == '\n' || c == '\t' || c == '\r' || c == '\f';

}

static struct metrics getmetrics(struct layout *layout, struct css_style *style)
{

    struct metrics metrics;
    int lineheight;
    int halfleading;

    font_choose(&metrics.choice, style->fontsize, style->bold, style->monospace, style->italic);
    metrics.glyphascent = font_getascent(layout->fonts, &metrics.choice);
    metrics.glyphheight = metrics.glyphascent + font_getdescent(layout->fonts, &metrics.choice);
    metrics.spacing = style->letterspacing;
    metrics.casing = (style->transform == CSS_TRANSFORM_UPPERCASE) ? FONT_UPPERCASE : (style->transform == CSS_TRANSFORM_LOWERCASE) ? FONT_LOWERCASE : (style->transform == CSS_TRANSFORM_CAPITALIZE) ? FONT_CAPITALIZE : 0;
    metrics.space = (font_getglyph(layout->fonts, &metrics.choice, ' ')->advance + 32) / 64 + metrics.spacing + style->wordspacing;
    lineheight = (style->lineheightset) ? style->lineheight : font_getlineheight(layout->fonts, &metrics.choice);
    halfleading = (lineheight - metrics.glyphheight) / 2;
    metrics.ascent = halfleading + metrics.glyphascent;
    metrics.descent = lineheight - metrics.ascent;

    return metrics;

}

struct pen
{

    int x;
    unsigned int previous;
    unsigned int last;

};

static void advance(struct layout *layout, struct metrics *metrics, struct pen *pen, unsigned int codepoint)
{

    struct font_glyph *glyph = font_getglyph(layout->fonts, &metrics->choice, font_setcase(codepoint, metrics->casing, pen->last));

    pen->x += glyph->advance + metrics->spacing * 64 + font_getkerning(layout->fonts, &metrics->choice, pen->previous, glyph->id);
    pen->previous = (codepoint == ' ') ? 0 : glyph->id;
    pen->last = codepoint;

}

static int measuretext(struct layout *layout, struct metrics *metrics, char *text, unsigned int length, unsigned int collapse)
{

    struct pen pen;
    unsigned int space = 0;
    unsigned int i = 0;

    pen.x = 0;
    pen.previous = 0;
    pen.last = 0;

    while (i < length)
    {

        unsigned int codepoint;

        if (collapse && isspace(text[i]))
        {

            if (!space)
                advance(layout, metrics, &pen, ' ');

            space = 1;
            i++;

            continue;

        }

        space = 0;
        i += utf8_read(text + i, length - i, &codepoint);
        advance(layout, metrics, &pen, codepoint);

    }

    return (pen.x + 32) / 64;

}

static unsigned int fitbytes(struct layout *layout, struct metrics *metrics, char *text, unsigned int length, int width)
{

    struct pen pen;
    unsigned int i = 0;

    pen.x = 0;
    pen.previous = 0;
    pen.last = 0;

    while (i < length)
    {

        unsigned int codepoint;
        unsigned int size = utf8_read(text + i, length - i, &codepoint);

        advance(layout, metrics, &pen, codepoint);

        if ((pen.x + 32) / 64 > width && i)
            break;

        i += size;

    }

    return (i) ? i : length;

}

static unsigned int addfragment(struct layout *layout, unsigned int node, unsigned int type, unsigned int text, unsigned int length, struct metrics *metrics, int x, int y, int width)
{

    struct layout_fragment *fragment;

    if (layout->fragmentcount >= LAYOUT_FRAGMENTS)
    {

        layout->full = 1;

        return NONE;

    }

    fragment = &layout->fragments[layout->fragmentcount];
    fragment->node = node;
    fragment->type = type;
    fragment->text = text;
    fragment->length = length;
    fragment->x = x;
    fragment->y = y;
    fragment->w = width;
    fragment->h = metrics->glyphheight;
    fragment->face = metrics->choice.face;
    fragment->size = metrics->choice.size;
    fragment->casing = metrics->casing;
    fragment->ascent = metrics->glyphascent;
    fragment->collapse = 0;
    fragment->depth = layout->atomicdepth;
    fragment->justify = 0;

    return layout->fragmentcount++;

}

static unsigned int addtextbytes(struct layout *layout, char *text, unsigned int length)
{

    unsigned int offset = layout->textcount;

    if (offset + length > LAYOUT_TEXTSIZE)
    {

        layout->full = 1;

        return NONE;

    }

    buffer_copy(layout->text + offset, text, length);

    layout->textcount += length;

    return offset;

}

static unsigned int addgenerated(struct layout *layout, unsigned int node, char *text, unsigned int length, struct metrics *metrics, int x, int y)
{

    unsigned int offset = addtextbytes(layout, text, length);

    if (offset == NONE)
        return NONE;

    return addfragment(layout, node, LAYOUT_FRAGMENT_GENERATED, offset, length, metrics, x, y, measuretext(layout, metrics, text, length, 0));

}

static unsigned int isempty(struct layout *layout, struct flow *flow)
{

    return layout->itemcount == flow->itemstart;

}

static struct band findspan(struct layout *layout, struct flow *flow, int top, int bottom)
{

    struct band band;
    unsigned int i;

    band.left = flow->boxleft;
    band.right = flow->boxright;
    band.below = top;

    for (i = layout->floatbase; i < layout->floatcount; i++)
    {

        struct layout_float *current = &layout->floats[i];

        if (bottom <= current->top || top >= current->bottom || current->right <= flow->boxleft || current->left >= flow->boxright)
            continue;

        if (current->side == CSS_FLOAT_LEFT)
            band.left = max(band.left, current->right);
        else
            band.right = min(band.right, current->left);

        if (band.below == top || current->bottom < band.below)
            band.below = current->bottom;

    }

    band.right = max(band.right, band.left);

    return band;

}

static struct band findband(struct layout *layout, struct flow *flow, int y)
{

    struct band band;
    unsigned int i;

    band.left = flow->boxleft;
    band.right = flow->boxright;
    band.below = y;

    for (i = layout->floatbase; i < layout->floatcount; i++)
    {

        struct layout_float *current = &layout->floats[i];

        if (y < current->top || y >= current->bottom || current->right <= flow->boxleft || current->left >= flow->boxright)
            continue;

        if (current->side == CSS_FLOAT_LEFT)
            band.left = max(band.left, current->right);
        else
            band.right = min(band.right, current->left);

        if (band.below == y || current->bottom < band.below)
            band.below = current->bottom;

    }

    band.right = max(band.right, band.left);

    return band;

}

static void shiftline(struct layout *layout, struct flow *flow, int dx)
{

    unsigned int i;

    for (i = flow->itemstart; i < layout->itemcount; i++)
    {

        struct layout_item *item = &layout->items[i];

        if (item->atomic)
            translate(layout, item->node, item->fragmentstart, item->fragmentend, dx, 0, 1);
        else if (item->fragmentstart != NONE)
            layout->fragments[item->fragmentstart].x += dx;

    }

    flow->x += dx;

}

static void fitline(struct layout *layout, struct flow *flow)
{

    struct band band;

    if (flow->type != FLOW_NORMAL)
        return;

    band = findband(layout, flow, flow->y);

    if (isempty(layout, flow))
        flow->x += band.left - flow->left;
    else if (band.left > flow->left)
        shiftline(layout, flow, band.left - flow->left);

    flow->left = band.left;
    flow->right = band.right;

}

static unsigned int dropline(struct layout *layout, struct flow *flow)
{

    struct band band;

    if (flow->type != FLOW_NORMAL || !isempty(layout, flow))
        return 0;

    band = findband(layout, flow, flow->y);

    if (band.below == flow->y)
        return 0;

    flow->y = band.below;

    fitline(layout, flow);

    return 1;

}

static int clearance(struct layout *layout, unsigned int clear, int y)
{

    unsigned int i;

    for (i = layout->floatbase; i < layout->floatcount; i++)
    {

        struct layout_float *current = &layout->floats[i];

        if (((current->side == CSS_FLOAT_LEFT && (clear & CSS_CLEAR_LEFT)) || (current->side == CSS_FLOAT_RIGHT && (clear & CSS_CLEAR_RIGHT))) && current->bottom > y)
            y = current->bottom;

    }

    return y;

}

static void startline(struct layout *layout, struct flow *flow)
{

    flow->collapsed = 0;

    if (isempty(layout, flow) && flow->pending)
    {

        flow->y += flow->pending;
        flow->pending = 0;

        fitline(layout, flow);

    }

}

static void additem(struct layout *layout, unsigned int node, unsigned int atomic, unsigned int fragmentstart, unsigned int fragmentend, int ascent, int descent, int shift)
{

    struct layout_item *item;

    if (layout->itemcount >= LAYOUT_ITEMS)
    {

        layout->full = 1;

        return;

    }

    item = &layout->items[layout->itemcount++];
    item->node = node;
    item->atomic = atomic;
    item->fragmentstart = fragmentstart;
    item->fragmentend = fragmentend;
    item->ascent = ascent;
    item->descent = descent;
    item->shift = shift;

}

static void translate(struct layout *layout, unsigned int node, unsigned int fragmentstart, unsigned int fragmentend, int dx, int dy, unsigned int self)
{

    unsigned int current = (self) ? node : getnode(layout, node)->first;
    unsigned int i;

    while (current)
    {

        struct layout_box *box = &layout->boxes[current];

        if (box->placed)
        {

            box->x += dx;
            box->y += dy;

        }

        current = html_next(layout->document, current, node);

        if (current == node)
            break;

    }

    for (i = fragmentstart; i < fragmentend; i++)
    {

        layout->fragments[i].x += dx;
        layout->fragments[i].y += dy;

    }

}

static void placemarker(struct layout *layout, int baseline)
{

    struct layout_fragment *fragment = &layout->fragments[layout->marker - 1];

    fragment->y = baseline - fragment->ascent;
    layout->marker = 0;

}

static struct css_style *getitemstyle(struct layout *layout, struct flow *flow, struct layout_item *item)
{

    unsigned int parent = getnode(layout, item->node)->parent;

    if (item->atomic)
        return getstyle(layout, item->node);

    return (parent == flow->node || item->node == flow->node) ? 0 : getstyle(layout, parent);

}

static unsigned int linealign(struct layout *layout, struct flow *flow, struct layout_item *item)
{

    struct css_style *style = getitemstyle(layout, flow, item);
    unsigned int align;

    if (flow->type != FLOW_FLEXROW)
        return (style) ? style->valign : CSS_VALIGN_BASELINE;

    align = getstyle(layout, flow->node)->alignitems;

    if (item->atomic && style->alignself != CSS_FLEX_AUTO)
        align = style->alignself;

    return (align == CSS_FLEX_CENTER) ? LINE_CENTER : (align == CSS_FLEX_END) ? CSS_VALIGN_BOTTOM : CSS_VALIGN_TOP;

}

static int alignitem(struct layout *layout, struct flow *flow, struct layout_item *item, int top, int baseline, int height, int middle)
{

    struct css_style *style = getitemstyle(layout, flow, item);

    switch (linealign(layout, flow, item))
    {

    case CSS_VALIGN_TOP:
        return top + item->ascent;

    case CSS_VALIGN_BOTTOM:
        return top + height - item->descent;

    case CSS_VALIGN_MIDDLE:
        return baseline - middle - (item->ascent + item->descent) / 2 + item->ascent;

    case LINE_CENTER:
        return top + half(height - item->ascent - item->descent) + item->ascent;

    }

    return baseline - ((style) ? style->valignoffset : 0);

}

static unsigned int countlinemargins(struct layout *layout, struct flow *flow)
{

    unsigned int count = 0;
    unsigned int i;

    for (i = flow->itemstart; i < layout->itemcount; i++)
    {

        struct layout_item *item = &layout->items[i];

        if (item->atomic)
            count += (getstyle(layout, item->node)->margin[CSS_LEFT].unit == CSS_UNIT_AUTO) + (getstyle(layout, item->node)->margin[CSS_RIGHT].unit == CSS_UNIT_AUTO);

    }

    return count;

}

static unsigned int innerspaces(struct layout *layout, struct layout_fragment *fragment)
{

    char *text = layout->document->text + fragment->text;
    unsigned int start = 0;
    unsigned int end = fragment->length;
    unsigned int count = 0;
    unsigned int i;

    if (!fragment->collapse)
        return 0;

    while (start < end && text[start] == ' ')
        start++;

    while (end > start && text[end - 1] == ' ')
        end--;

    for (i = start; i < end; i++)
    {

        if (text[i] == ' ')
            count++;

    }

    return count;

}

static int justifyspace(struct layout *layout, struct flow *flow, int free)
{

    unsigned int spaces = 0;
    unsigned int i;

    for (i = flow->itemstart; i < layout->itemcount; i++)
    {

        struct layout_item *item = &layout->items[i];

        if (!item->atomic && item->fragmentstart != NONE && layout->fragments[item->fragmentstart].type == LAYOUT_FRAGMENT_TEXT)
            spaces += innerspaces(layout, &layout->fragments[item->fragmentstart]);

    }

    return (spaces) ? min((int)(free / (int)spaces), 255) : 0;

}

static void flushline(struct layout *layout, struct flow *flow, unsigned int forced)
{

    struct metrics strut = getmetrics(layout, getstyle(layout, flow->node));
    struct css_style *style = getstyle(layout, flow->node);
    int ascent = (flow->type == FLOW_FLEXROW) ? 0 : strut.ascent;
    int descent = (flow->type == FLOW_FLEXROW) ? 0 : strut.descent;
    int used = flow->x - flow->left;
    int middle = style->fontsize / 4;
    int tallest = 0;
    int dx = 0;
    int free = 0;
    unsigned int automargins = 0;
    int baseline;
    int firstbaseline = 0;
    int extra = 0;
    unsigned int wrapline = flow->wrapline;
    unsigned int i;

    flow->wrapline = 0;

    if (isempty(layout, flow))
    {

        if (forced)
        {

            startline(layout, flow);

            flow->y += strut.ascent + strut.descent;

        }

        flow->x = flow->left;
        flow->space = 0;

        fitline(layout, flow);

        return;

    }

    for (i = flow->itemstart; i < layout->itemcount; i++)
    {

        struct layout_item *item = &layout->items[i];
        struct css_style *itemstyle = getitemstyle(layout, flow, item);
        int height = item->ascent + item->descent;
        int offset = (itemstyle) ? itemstyle->valignoffset : 0;

        switch (linealign(layout, flow, item))
        {

        case CSS_VALIGN_TOP:
        case CSS_VALIGN_BOTTOM:
        case LINE_CENTER:
            tallest = max(tallest, height);

            break;

        case CSS_VALIGN_MIDDLE:
            ascent = max(ascent, height / 2 + middle);
            descent = max(descent, height - height / 2 - middle);

            break;

        default:
            ascent = max(ascent, item->ascent + offset);
            descent = max(descent, item->descent - offset);

            break;

        }

    }

    descent = max(descent, tallest - ascent);

    if (flow->type == FLOW_FLEXROW)
    {

        automargins = countlinemargins(layout, flow);
        free = max(flow->right - flow->left - used, 0);

        if (!automargins)
            dx = (style->justify == CSS_FLEX_CENTER) ? half(free) : (style->justify == CSS_FLEX_END) ? free : 0;

    }

    else if (style->align == CSS_ALIGN_CENTER || style->align == CSS_ALIGN_WEBKITCENTER)
    {

        dx = max((flow->right - flow->left - used) / 2, 0);

    }

    else if (style->align == CSS_ALIGN_RIGHT)
    {

        dx = max(flow->right - flow->left - used, 0);

    }

    if (style->align == CSS_ALIGN_JUSTIFY && wrapline && !forced && flow->type != FLOW_FLEXROW && !layout->measuring)
        extra = justifyspace(layout, flow, max(flow->right - flow->left - used, 0));

    baseline = flow->y + ascent;

    for (i = flow->itemstart; i < layout->itemcount; i++)
    {

        struct layout_item *item = &layout->items[i];
        int itembaseline = alignitem(layout, flow, item, flow->y, baseline, ascent + descent, middle);

        if (flow->type == FLOW_FLEXROW && i == flow->itemstart)
            firstbaseline = itembaseline;

        if (automargins && item->atomic && getstyle(layout, item->node)->margin[CSS_LEFT].unit == CSS_UNIT_AUTO)
            dx += free / (int)automargins;

        if (item->atomic)
        {

            translate(layout, item->node, item->fragmentstart, item->fragmentend, dx, itembaseline - item->ascent - flow->y, 1);

        }

        else if (item->fragmentstart != NONE)
        {

            struct layout_fragment *fragment = &layout->fragments[item->fragmentstart];

            fragment->x += dx;
            fragment->y = itembaseline - item->shift;

            if (extra && fragment->type == LAYOUT_FRAGMENT_TEXT)
            {

                int widened = innerspaces(layout, fragment) * extra;

                fragment->justify = extra;
                fragment->w += widened;
                dx += widened;

            }

        }

        if (automargins && item->atomic && getstyle(layout, item->node)->margin[CSS_RIGHT].unit == CSS_UNIT_AUTO)
            dx += free / (int)automargins;

    }

    if (layout->marker && layout->markerdepth == layout->atomicdepth && !layout->measuring)
        placemarker(layout, baseline);

    layout->baseline = (flow->type == FLOW_FLEXROW) ? firstbaseline : baseline;
    layout->baselinedepth = layout->atomicdepth;

    layout->extent = max(layout->extent, flow->left + used);
    layout->itemcount = flow->itemstart;
    flow->y = baseline + descent;
    flow->x = flow->left;
    flow->space = 0;

    fitline(layout, flow);

    if (flow->deferredcount)
    {

        unsigned int deferred[FLOWDEFERRED];
        unsigned int count = flow->deferredcount;

        buffer_copy(deferred, flow->deferred, sizeof (unsigned int) * count);

        flow->deferredcount = 0;

        for (i = 0; i < count; i++)
            placefloat(layout, flow, deferred[i]);

    }

}

static void closefragment(struct text *text)
{

    text->open = NONE;

}

static void placepiece(struct layout *layout, struct flow *flow, struct text *text, unsigned int start, unsigned int end, int width, int spacewidth)
{

    struct layout_fragment *fragment = (text->open != NONE) ? &layout->fragments[text->open] : 0;

    startline(layout, flow);

    if (fragment)
    {

        fragment->length = end - fragment->text;
        fragment->w += spacewidth + width;

    }

    else
    {

        unsigned int leading = spacewidth && flow->space == text->node && start > getnode(layout, text->node)->text;
        struct layout_item *item = (!isempty(layout, flow)) ? &layout->items[layout->itemcount - 1] : 0;

        if (spacewidth && !leading && item && !item->atomic && item->fragmentstart == layout->fragmentcount - 1 && layout->fragments[item->fragmentstart].node == flow->space)
            layout->fragments[item->fragmentstart].w += spacewidth;

        if (leading)
        {

            start--;
            width += spacewidth;

        }

        else
        {

            flow->x += spacewidth;

        }

        spacewidth = 0;
        text->open = addfragment(layout, text->node, LAYOUT_FRAGMENT_TEXT, start, end - start, &text->metrics, flow->x, flow->y, width);

        if (text->open != NONE)
        {

            layout->fragments[text->open].collapse = text->collapse;

            additem(layout, text->node, 0, text->open, text->open + 1, text->metrics.ascent, text->metrics.descent, text->metrics.glyphascent);

        }

    }

    flow->x += spacewidth + width;
    flow->space = 0;

}

static void countwrap(struct layout *layout, struct flow *flow)
{

    layout->wrapped++;
    flow->wrapline = 1;

    if (flow->right >= layout->wrapedge)
        layout->edgewraps++;

}

static void placeword(struct layout *layout, struct flow *flow, struct text *text, unsigned int start, unsigned int end)
{

    char *data = text->data;
    int width = measuretext(layout, &text->metrics, data + start, end - start, 0);
    int spacewidth = (flow->space && !isempty(layout, flow)) ? text->metrics.space : 0;
    unsigned int visible = end;
    int fit;

    while (!text->collapse && visible > start && data[visible - 1] == ' ')
        visible--;

    fit = (visible < end) ? measuretext(layout, &text->metrics, data + start, visible - start, 0) : width;

    if (text->wrap && !isempty(layout, flow) && flow->x + spacewidth + fit > flow->right)
    {

        countwrap(layout, flow);

        closefragment(text);
        flushline(layout, flow, 0);

        spacewidth = 0;

    }

    while (text->wrap && fit > flow->right - flow->left && dropline(layout, flow));

    while (text->wrap && ((text->breaking & (CSS_BREAK_WORDBREAK | CSS_BREAK_OVERFLOWWRAP)) || (!layout->minimum && (text->breaking & CSS_BREAK_BREAKWORD))) && isempty(layout, flow) && fit > flow->right - flow->left && visible - start > 1)
    {

        unsigned int split = fitbytes(layout, &text->metrics, data + start, end - start, flow->right - flow->left);

        if (split >= end - start)
            break;

        countwrap(layout, flow);

        placepiece(layout, flow, text, start, start + split, measuretext(layout, &text->metrics, data + start, split, 0), 0);
        closefragment(text);
        flushline(layout, flow, 0);

        start += split;
        width = measuretext(layout, &text->metrics, data + start, end - start, 0);
        fit = (visible > start) ? measuretext(layout, &text->metrics, data + start, visible - start, 0) : 0;

    }

    placepiece(layout, flow, text, start, end, width, spacewidth);

}

static unsigned int isletter(char c)
{

    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c & 0x80);

}

static unsigned int breaksafter(char *data, unsigned int start, unsigned int stop)
{

    if (data[stop - 1] == '-')
        return stop - start > 1 && isletter(data[stop - 2]) && isletter(data[stop]);

    if (stop - start > 3 && (unsigned char)data[stop - 3] == 0xE2 && (unsigned char)data[stop - 2] == 0x80 && (unsigned char)data[stop - 1] == 0x94)
        return !isspace(data[stop]);

    return 0;

}

static void addtext(struct layout *layout, struct flow *flow, unsigned int node)
{

    struct html_node *textnode = getnode(layout, node);
    struct css_style *style = getstyle(layout, textnode->parent);
    unsigned int whitespace = style->whitespace;
    unsigned int breaks = whitespace == CSS_WHITESPACE_PRE || whitespace == CSS_WHITESPACE_PREWRAP || whitespace == CSS_WHITESPACE_PRELINE;
    unsigned int end = textnode->text + textnode->length;
    struct text text;
    unsigned int i = textnode->text;
    unsigned int started = 0;

    text.node = node;
    text.metrics = getmetrics(layout, style);
    text.data = layout->document->text;
    text.open = NONE;
    text.collapse = whitespace != CSS_WHITESPACE_PRE && whitespace != CSS_WHITESPACE_PREWRAP;
    text.wrap = whitespace == CSS_WHITESPACE_NORMAL || whitespace == CSS_WHITESPACE_PRELINE || whitespace == CSS_WHITESPACE_PREWRAP;
    text.breaking = style->breaking;

    while (i < end)
    {

        char c = text.data[i];
        unsigned int stop = i;

        if (breaks && c == '\n')
        {

            closefragment(&text);
            flushline(layout, flow, 1);

            i++;

            continue;

        }

        if (!text.collapse && c == '\t')
        {

            int tab = text.metrics.space * 8;

            closefragment(&text);
            startline(layout, flow);

            if (tab)
                flow->x = flow->left + ((flow->x - flow->left) / tab + 1) * tab;

            i++;

            continue;

        }

        if (text.collapse && isspace(c))
        {

            flow->space = node;
            i++;

            continue;

        }

        while (stop < end && !((text.collapse && isspace(text.data[stop])) || (!text.collapse && (text.data[stop] == '\n' || text.data[stop] == '\t'))))
        {

            stop++;

            if (text.wrap && stop < end && breaksafter(text.data, i, stop))
                break;

            if (text.wrap && !text.collapse && stop < end && text.data[stop - 1] == ' ' && text.data[stop] != ' ')
                break;

        }

        if (flow->type == FLOW_FLEXROW && !started)
        {

            flow->space = 0;

            if (!isempty(layout, flow))
                flow->x += getcolumngap(style, flow->right - flow->left);

        }

        started = 1;

        if (text.collapse && text.open != NONE && flow->space)
        {

            int width = measuretext(layout, &text.metrics, text.data + i, stop - i, 0);

            if (!text.wrap || flow->x + text.metrics.space + width <= flow->right)
            {

                placepiece(layout, flow, &text, i, stop, width, text.metrics.space);

                i = stop;

                continue;

            }

        }

        if (text.open != NONE && flow->space)
            closefragment(&text);

        placeword(layout, flow, &text, i, stop);

        i = stop;

    }

}

static int horizontalextra(struct css_style *style, int base, unsigned int side)
{

    return resolve(&style->margin[side], base) + style->borderwidth[side] + resolve(&style->padding[side], base);

}

static void layoutinline(struct layout *layout, struct flow *flow, unsigned int node)
{

    struct css_style *style = getstyle(layout, node);
    int base = flow->boxright - flow->boxleft;
    int left = horizontalextra(style, base, CSS_LEFT);
    int right = horizontalextra(style, base, CSS_RIGHT);
    unsigned int child;

    if (left)
    {

        if (flow->space && !isempty(layout, flow))
            flow->x += getmetrics(layout, style).space;

        flow->space = 0;
        flow->x += left;

    }

    for (child = getnode(layout, node)->first; child; child = getnode(layout, child)->next)
        layoutnode(layout, flow, child);

    flow->x += right;

}

static void getlabel(struct layout *layout, unsigned int node, struct label *label)
{

    struct html_document *document = layout->document;
    struct html_node *element = getnode(layout, node);
    char *name = html_getstring(document, element->name);
    char *text = 0;

    label->length = 0;
    label->placeholder = 0;

    if (element->tag == HTML_TAG_IMG)
    {

        text = html_getattribute(document, node, "alt");

    }

    else if (element->tag == HTML_TAG_INPUT)
    {

        char *type = html_getattribute(document, node, "type");

        if (type && (cstring_match(type, "checkbox") || cstring_match(type, "radio") || cstring_match(type, "range") || cstring_match(type, "color")))
            return;

        text = html_getattribute(document, node, "value");

        if (!text && type && cstring_match(type, "submit"))
            text = "Submit";

        if (!text && type && cstring_match(type, "reset"))
            text = "Reset";

        if (!text || !text[0])
        {

            text = html_getattribute(document, node, "placeholder");
            label->placeholder = 1;

        }

    }

    else if (element->tag == HTML_TAG_TEXTAREA)
    {

        if (!element->first || (getnode(layout, element->first)->type == HTML_NODE_TEXT && !getnode(layout, element->first)->length))
        {

            text = html_getattribute(document, node, "placeholder");
            label->placeholder = 1;

        }

        else if (getnode(layout, element->first)->type == HTML_NODE_TEXT)
        {

            struct html_node *textnode = getnode(layout, element->first);

            label->length = (textnode->length < LABELSIZE) ? textnode->length : LABELSIZE;

            buffer_copy(label->text, html_getstring(document, textnode->text), label->length);

        }

    }

    else if (element->tag == HTML_TAG_SELECT)
    {

        unsigned int current = html_next(document, node, node);
        unsigned int option = 0;

        while (current)
        {

            if (getnode(layout, current)->tag == HTML_TAG_OPTION && (!option || html_getattribute(document, current, "selected")))
                option = current;

            current = html_next(document, current, node);

        }

        if (option && getnode(layout, option)->first && getnode(layout, getnode(layout, option)->first)->type == HTML_NODE_TEXT)
        {

            struct html_node *textnode = getnode(layout, getnode(layout, option)->first);

            label->length = (textnode->length < LABELSIZE) ? textnode->length : LABELSIZE;

            buffer_copy(label->text, html_getstring(document, textnode->text), label->length);

        }

    }

    else if (!cstring_match(name, "textarea"))
    {

        text = name;

    }

    if (text)
    {

        unsigned int length = cstring_length(text);

        label->length = (length < LABELSIZE) ? length : LABELSIZE;

        buffer_copy(label->text, text, label->length);

    }

    while (label->length && isspace(label->text[label->length - 1]))
        label->length--;

}

static unsigned int isembedded(unsigned int tag)
{

    return tag == HTML_TAG_CANVAS || tag == HTML_TAG_VIDEO || tag == HTML_TAG_IFRAME;

}

static unsigned int attributesize(struct layout *layout, unsigned int node, char *name, unsigned int fallback)
{

    char *value = html_getattribute(layout->document, node, name);

    return (value && cstring_isdigit(value[0])) ? cstring_read_value(value, cstring_length(value), 10) : fallback;

}

static unsigned int ischeckable(struct layout *layout, unsigned int node)
{

    char *type = html_getattribute(layout->document, node, "type");

    return getnode(layout, node)->tag == HTML_TAG_INPUT && type && (cstring_match(type, "checkbox") || cstring_match(type, "radio"));

}

static unsigned int isauthorsize(struct layout *layout, unsigned int node, struct css_length *length, char *name)
{

    char *value = html_getattribute(layout->document, node, name);

    if (length->unit == CSS_UNIT_AUTO)
        return 0;

    return !(value && length->unit == CSS_UNIT_PX && length->value == (int)cstring_read_value(value, cstring_length(value), 10));

}

unsigned int layout_brokenmode(struct layout *layout, unsigned int node)
{

    char *src = html_getattribute(layout->document, node, "src");
    char *alt = html_getattribute(layout->document, node, "alt");

    if (getnode(layout, node)->tag != HTML_TAG_IMG || !src || !src[0] || layout->picture[node] || node >= layout->attempted || !alt)
        return LAYOUT_BROKEN_NONE;

    if (getstyle(layout, node)->display != CSS_DISPLAY_INLINE && getstyle(layout, node)->display != CSS_DISPLAY_INLINEBLOCK)
        return LAYOUT_BROKEN_NONE;

    if (getstyle(layout, getnode(layout, node)->parent)->flexbox || getstyle(layout, getnode(layout, node)->parent)->display == CSS_DISPLAY_GRID)
        return LAYOUT_BROKEN_NONE;

    if (!alt[0])
        return (getstyle(layout, node)->width.unit != CSS_UNIT_AUTO && getstyle(layout, node)->height.unit != CSS_UNIT_AUTO) ? LAYOUT_BROKEN_NONE : LAYOUT_BROKEN_EMPTY;

    if (isauthorsize(layout, node, &getstyle(layout, node)->width, "width") && isauthorsize(layout, node, &getstyle(layout, node)->height, "height"))
        return LAYOUT_BROKEN_NONE;

    return LAYOUT_BROKEN_TEXT;

}

static unsigned int hastextbaseline(struct layout *layout, unsigned int node)
{

    char *type = html_getattribute(layout->document, node, "type");

    if (getnode(layout, node)->tag == HTML_TAG_SELECT || layout_brokenmode(layout, node) == LAYOUT_BROKEN_TEXT)
        return 1;

    return getnode(layout, node)->tag == HTML_TAG_INPUT && !ischeckable(layout, node) && !(type && cstring_match(type, "image"));

}

static int replacedwidth(struct layout *layout, unsigned int node, struct metrics *metrics, int labelwidth)
{

    struct html_document *document = layout->document;
    struct html_node *element = getnode(layout, node);
    char *size = html_getattribute(document, node, "size");
    char *type = html_getattribute(document, node, "type");
    int charwidth = max(font_getaveragewidth(layout->fonts, &metrics->choice), 1);
    int widest = font_getboxwidth(layout->fonts, &metrics->choice);

    if (ischeckable(layout, node))
        return (getstyle(layout, node)->appearance) ? 0 : CHECKBOXSIZE;

    if (element->tag == HTML_TAG_INPUT && !(type && (cstring_match(type, "submit") || cstring_match(type, "button") || cstring_match(type, "reset") || cstring_match(type, "image"))))
        return charwidth * ((size) ? (int)cstring_read_value(size, cstring_length(size), 10) : 20) + max(widest - charwidth, 0);

    if (element->tag == HTML_TAG_SELECT)
        return (getstyle(layout, node)->appearance || !html_isdropdown(document, node)) ? labelwidth : labelwidth + 16 + getstyle(layout, node)->fontsize / 4;

    if (cstring_match(html_getstring(document, element->name), "textarea"))
    {

        char *cols = html_getattribute(document, node, "cols");

        return charwidth * ((cols) ? (int)cstring_read_value(cols, cstring_length(cols), 10) : 20) + SCROLLBARWIDTH;

    }

    return max(labelwidth, 16);

}

static unsigned int haswidth(struct layout *layout, unsigned int node)
{

    struct css_style *style = getstyle(layout, node);

    if (node == layout->autonode)
        return 0;

    if (style->width.unit == CSS_UNIT_PERCENT)
        return !layout->measuring || node == layout->measured;

    return style->width.unit == CSS_UNIT_PX;

}

static int layoutreplaced(struct layout *layout, unsigned int node, int x, int top, int availw)
{

    struct css_style *style = getstyle(layout, node);
    struct layout_box *box = &layout->boxes[node];
    struct metrics metrics = getmetrics(layout, style);
    struct label label;
    int labelwidth;
    int bl = style->borderwidth[CSS_LEFT] + resolve(&style->padding[CSS_LEFT], availw);
    int br = style->borderwidth[CSS_RIGHT] + resolve(&style->padding[CSS_RIGHT], availw);
    int bt = style->borderwidth[CSS_TOP] + resolve(&style->padding[CSS_TOP], availw);
    int bb = style->borderwidth[CSS_BOTTOM] + resolve(&style->padding[CSS_BOTTOM], availw);
    struct layout_picture *picture = (layout->picture[node]) ? &layout->pictures[layout->picture[node] - 1] : 0;
    struct layout_picture embedded;
    unsigned int sized = haswidth(layout, node);
    struct css_style *parent = getstyle(layout, getnode(layout, node)->parent);
    unsigned int haspercent = style->height.unit == CSS_UNIT_PERCENT && parent->height.unit == CSS_UNIT_PX;
    unsigned int hasheight = style->height.unit == CSS_UNIT_PX || haspercent;
    unsigned int ratioed = 0;
    int width;
    int natural;
    int height = (haspercent) ? resolve(&style->height, parent->height.value) : (hasheight) ? style->height.value : metrics.ascent + metrics.descent;
    char *rows = html_getattribute(layout->document, node, "rows");

    if (!picture && isembedded(getnode(layout, node)->tag))
    {

        embedded.width = attributesize(layout, node, "width", 300);
        embedded.height = attributesize(layout, node, "height", 150);
        embedded.ratiowidth = (getnode(layout, node)->tag == HTML_TAG_IFRAME) ? 0 : embedded.width;
        embedded.ratioheight = (getnode(layout, node)->tag == HTML_TAG_IFRAME) ? 0 : embedded.height;
        picture = &embedded;

    }

    getlabel(layout, node, &label);

    if (layout_brokenmode(layout, node))
    {

        sized = 0;
        hasheight = 0;
        height = (layout_brokenmode(layout, node) == LAYOUT_BROKEN_TEXT) ? metrics.ascent + metrics.descent : 0;

        if (layout_brokenmode(layout, node) == LAYOUT_BROKEN_EMPTY)
            label.length = 0;

    }

    labelwidth = measuretext(layout, &metrics, label.text, label.length, 1);
    width = (sized) ? resolve(&style->width, availw) : (layout_brokenmode(layout, node) == LAYOUT_BROKEN_EMPTY) ? 0 : replacedwidth(layout, node, &metrics, labelwidth);

    if (!hasheight && getnode(layout, node)->tag == HTML_TAG_SELECT)
        height += 2;

    if (!hasheight && ischeckable(layout, node))
        height = (style->appearance) ? 0 : (sized) ? width : CHECKBOXSIZE;

    if (hasheight && !sized && ischeckable(layout, node) && !style->appearance)
        width = height;

    if (style->height.unit != CSS_UNIT_PX && cstring_match(html_getstring(layout->document, getnode(layout, node)->name), "textarea"))
        height = (metrics.ascent + metrics.descent) * ((rows) ? (int)cstring_read_value(rows, cstring_length(rows), 10) : 2);

    if (style->borderbox && sized)
        width = max(width - bl - br, 0);

    if (style->borderbox && hasheight)
        height = max(height - bt - bb, 0);

    if (layout->heightnode == node)
    {

        height = max(layout->forceheight - bt - bb, 0);
        hasheight = 1;

    }

    if (!picture && sized && !hasheight && getnode(layout, node)->tag == HTML_TAG_IMG && style->display != CSS_DISPLAY_INLINEBLOCK)
    {

        int ratiowidth = (int)attributesize(layout, node, "width", 0);
        int ratioheight = (int)attributesize(layout, node, "height", 0);

        ratioed = 1;

        if (style->aspect && style->borderbox)
            height = max((width + bl + br) * 1000 / (int)style->aspect - bt - bb, 0);
        else if (style->aspect)
            height = width * 1000 / (int)style->aspect;
        else if (ratiowidth && ratioheight)
            height = width * ratioheight / ratiowidth;

    }

    if (picture)
    {

        int ratiowidth = (style->aspect && !(style->aspectauto && picture->ratiowidth && picture->ratioheight)) ? (int)style->aspect : (int)picture->ratiowidth;
        int ratioheight = (style->aspect && !(style->aspectauto && picture->ratiowidth && picture->ratioheight)) ? 1000 : (int)picture->ratioheight;

        if (!sized && !hasheight)
            width = (picture->width) ? (int)picture->width : (picture->height && ratioheight) ? (int)picture->height * ratiowidth / ratioheight : (ratioheight) ? max(availw - bl - br - resolve(&style->margin[CSS_LEFT], availw) - resolve(&style->margin[CSS_RIGHT], availw), 0) : 300;
        else if (!sized)
            width = (ratioheight) ? height * ratiowidth / ratioheight : (picture->width) ? (int)picture->width : 300;

        if (!hasheight)
            height = (!sized && picture->width && picture->height) ? (int)picture->height : (ratiowidth) ? width * ratioheight / ratiowidth : (picture->height) ? (int)picture->height : 150;

        label.length = 0;

    }

    if (picture && style->maxheight.unit == CSS_UNIT_PX && height > style->maxheight.value - ((style->borderbox) ? bt + bb : 0))
    {

        height = max(style->maxheight.value - ((style->borderbox) ? bt + bb : 0), 0);

        if (!sized && picture->ratioheight)
            width = height * (int)picture->ratiowidth / (int)picture->ratioheight;

    }

    if (picture && style->minheight.unit == CSS_UNIT_PX && height < style->minheight.value - ((style->borderbox) ? bt + bb : 0))
    {

        height = style->minheight.value - ((style->borderbox) ? bt + bb : 0);

        if (!sized && picture->ratioheight)
            width = height * (int)picture->ratiowidth / (int)picture->ratioheight;

    }

    natural = width;

    if (style->maxwidth.unit == CSS_UNIT_PX || style->maxwidth.unit == CSS_UNIT_PERCENT)
        width = min(width, resolve(&style->maxwidth, availw) - ((style->borderbox) ? bl + br : 0));

    if (!layout->measuring)
        width = min(width, max(availw - bl - br - resolve(&style->margin[CSS_LEFT], availw) - resolve(&style->margin[CSS_RIGHT], availw), 0));

    if (layout->forcenode == node)
    {

        width = max(layout->forcewidth - bl - br, 0);
        layout->forcenode = 0;

    }

    if ((picture || ratioed) && !hasheight && width != natural && natural > 0)
        height = height * width / natural;

    box->placed = 1;
    box->x = x + resolve(&style->margin[CSS_LEFT], availw);
    box->y = top;
    box->w = bl + width + br;

    if (style->display != CSS_DISPLAY_INLINE && style->display != CSS_DISPLAY_INLINEBLOCK && style->margin[CSS_LEFT].unit == CSS_UNIT_AUTO)
        box->x = x + max((style->margin[CSS_RIGHT].unit == CSS_UNIT_AUTO) ? half(availw - box->w) : availw - box->w - resolve(&style->margin[CSS_RIGHT], availw), 0);

    box->h = bt + height + bb;

    if (!picture && hastextbaseline(layout, node))
    {

        layout->baseline = top + bt + (height - metrics.glyphheight) / 2 + metrics.glyphascent;
        layout->baselinedepth = layout->atomicdepth;

    }

    if (ischeckable(layout, node))
    {

        layout->baseline = top + bt + height + bb;
        layout->baselinedepth = layout->atomicdepth;

    }

    if (label.length && width > 0 && getnode(layout, node)->tag == HTML_TAG_TEXTAREA)
    {

        unsigned int start = 0;
        int linetop = top + bt;

        while (start < label.length && linetop + metrics.glyphheight <= top + bt + height)
        {

            unsigned int end = start;
            unsigned int length;
            unsigned int index;

            while (end < label.length && label.text[end] != '\n')
                end++;

            length = end - start;

            while (length > 1 && measuretext(layout, &metrics, label.text + start, length, 1) > width)
                length--;

            index = (length) ? addgenerated(layout, node, label.text + start, length, &metrics, box->x + bl, linetop) : NONE;

            if (index != NONE && label.placeholder)
                layout->fragments[index].type = LAYOUT_FRAGMENT_PLACEHOLDER;

            linetop += metrics.ascent + metrics.descent;
            start = end + 1;

        }

    }

    else if (label.length && width > 0)
    {

        unsigned int length = label.length;
        int labeltop = (getnode(layout, node)->tag == HTML_TAG_TEXTAREA) ? 0 : (height - metrics.glyphheight) / 2;
        unsigned int index = NONE;

        while (length > 1 && measuretext(layout, &metrics, label.text, length, 1) > width)
            length--;

        if (height >= metrics.glyphheight)
            index = addgenerated(layout, node, label.text, length, &metrics, box->x + bl, top + bt + labeltop);

        if (index != NONE && label.placeholder)
            layout->fragments[index].type = LAYOUT_FRAGMENT_PLACEHOLDER;

    }

    layout->extent = max(layout->extent, box->x + box->w);

    return box->h;

}

static unsigned int isreplaced(struct layout *layout, unsigned int node)
{

    struct html_node *element = getnode(layout, node);

    return element->tag == HTML_TAG_IMG || element->tag == HTML_TAG_SVG || element->tag == HTML_TAG_INPUT || element->tag == HTML_TAG_SELECT || element->tag == HTML_TAG_TEXTAREA || isembedded(element->tag);

}

static int placesized(struct layout *layout, unsigned int node, int x, int top, int ml, int mr, int width)
{

    int height;

    layout->forcenode = node;
    layout->forcewidth = width;
    layout->marginnode = node;
    layout->forceleft = ml;
    layout->forceright = mr;
    height = layoutblock(layout, node, x, top, ml + width + mr);
    layout->marginnode = 0;

    return height;

}

static int measure(struct layout *layout, unsigned int node, int availw)
{

    struct css_style *style = getstyle(layout, node);
    struct layout_measure *cached = &layout->measures[node];
    unsigned int fragmentcount = layout->fragmentcount;
    unsigned int floatcount = layout->floatcount;
    unsigned int textcount = layout->textcount;
    unsigned int marker = layout->marker;
    unsigned int truncated = layout->truncated;
    int extent = layout->extent;
    int wrapedge = layout->wrapedge;
    unsigned int edgewraps = layout->edgewraps;
    int ml = resolve(&style->margin[CSS_LEFT], availw);
    int needed;
    int extra;

    if (cached->availw == availw && !layout->minimum)
        return cached->width;

    if (layout->measuring >= MEASUREDEPTH)
    {

        layout->truncated = 1;

        return max(availw - ml - resolve(&style->margin[CSS_RIGHT], availw), 0);

    }

    if (!layout->measuring)
        layout->measured = node;

    layout->wrapedge = availw - resolve(&style->margin[CSS_RIGHT], availw) - style->borderwidth[CSS_RIGHT] - resolve(&style->padding[CSS_RIGHT], availw);
    layout->edgewraps = 0;
    layout->measuring++;
    layout->truncated = 0;
    layout->extent = 0;

    layoutblock(layout, node, 0, 0, availw);

    needed = (layout->extent > 0) ? layout->extent - ml - resolve(&style->margin[CSS_RIGHT], availw) : 0;

    if ((node != layout->autonode && (style->width.unit == CSS_UNIT_PX || (style->width.unit == CSS_UNIT_PERCENT && layout->measuring == 1 && !layout->minimum))) || isreplaced(layout, node))
        needed = layout->boxes[node].w;

    needed = max(needed, 0);

    if (!layout->minimum && layout->edgewraps)
        needed = max(needed, availw - ml - resolve(&style->margin[CSS_RIGHT], availw));

    extra = style->borderwidth[CSS_LEFT] + style->borderwidth[CSS_RIGHT] + resolve(&style->padding[CSS_LEFT], availw) + resolve(&style->padding[CSS_RIGHT], availw);

    if (style->maxwidth.unit == CSS_UNIT_PX)
        needed = min(needed, style->maxwidth.value + ((style->borderbox) ? 0 : extra));

    if (style->minwidth.unit == CSS_UNIT_PX)
        needed = max(needed, style->minwidth.value + ((style->borderbox) ? 0 : extra));

    if (!layout->truncated && !layout->minimum && layout->measured == node)
    {

        cached->availw = availw;
        cached->width = needed;

    }

    layout->measuring--;
    layout->truncated = layout->truncated || truncated;
    layout->wrapedge = wrapedge;
    layout->edgewraps = edgewraps;
    layout->fragmentcount = fragmentcount;
    layout->floatcount = floatcount;
    layout->textcount = textcount;
    layout->marker = marker;
    layout->extent = extent;

    return needed;

}

static void placeatomic(struct layout *layout, struct flow *flow, unsigned int node)
{

    struct css_style *style = getstyle(layout, node);
    struct css_style *container = getstyle(layout, flow->node);
    int availw = flow->boxright - flow->boxleft;
    int ml = resolve(&style->margin[CSS_LEFT], availw);
    int mr = resolve(&style->margin[CSS_RIGHT], availw);
    int mt = resolve(&style->margin[CSS_TOP], availw);
    int mb = resolve(&style->margin[CSS_BOTTOM], availw);
    int width = measure(layout, node, availw);
    int spacewidth = (flow->space && !isempty(layout, flow) && flow->type == FLOW_NORMAL) ? getmetrics(layout, container).space : 0;
    int gap = (flow->type == FLOW_FLEXROW && !isempty(layout, flow)) ? getcolumngap(container, flow->right - flow->left) : 0;
    unsigned int wrap = container->whitespace == CSS_WHITESPACE_NORMAL || container->whitespace == CSS_WHITESPACE_PRELINE || container->whitespace == CSS_WHITESPACE_PREWRAP;
    unsigned int fragmentstart;
    unsigned int first;
    int height;
    int ascent;

    if (wrap && !isempty(layout, flow) && flow->x + spacewidth + gap + ml + width + mr > flow->right)
    {

        countwrap(layout, flow);

        flushline(layout, flow, 0);

        spacewidth = 0;
        gap = 0;

    }

    while (ml + width + mr > flow->right - flow->left && dropline(layout, flow));

    first = isempty(layout, flow);

    startline(layout, flow);

    flow->x += spacewidth + gap;
    fragmentstart = layout->fragmentcount;
    layout->atomicdepth++;
    layout->baselinedepth = NONE;

    height = placesized(layout, node, flow->x, flow->y + mt, ml, mr, width);

    layout->atomicdepth--;

    if (first && flow->type == FLOW_NORMAL && !layout->measuring)
    {

        struct band band = findspan(layout, flow, flow->y, flow->y + mt + height + mb);
        unsigned int tries;

        for (tries = 0; tries < LAYOUT_FLOATS && band.right - band.left < ml + width + mr && band.below > flow->y; tries++)
        {

            translate(layout, node, fragmentstart, layout->fragmentcount, 0, band.below - flow->y, 1);

            flow->y = band.below;
            band = findspan(layout, flow, flow->y, flow->y + mt + height + mb);

        }

        if (band.left != flow->left && band.right - band.left >= ml + width + mr)
        {

            translate(layout, node, fragmentstart, layout->fragmentcount, band.left - flow->left, 0, 1);

            flow->x += band.left - flow->left;

        }

        flow->left = band.left;
        flow->right = band.right;

    }

    ascent = mt + height + mb;

    if (flow->type == FLOW_NORMAL && getstyle(layout, node)->flexbox)
        ascent = min(max(flexbaseline(layout, node, fragmentstart) - flow->y, 0), mt + height + mb);
    else if (layout->baselinedepth == layout->atomicdepth + 1)
        ascent = min(max(layout->baseline - flow->y, 0), mt + height + mb);

    additem(layout, node, 1, fragmentstart, layout->fragmentcount, ascent, mt + height + mb - ascent, 0);

    flow->x += ml + layout->boxes[node].w + mr;
    flow->space = 0;

}

static int collapse(int a, int b)
{

    if (a >= 0 && b >= 0)
        return max(a, b);

    if (a < 0 && b < 0)
        return min(a, b);

    return a + b;

}

static void layoutblockchild(struct layout *layout, struct flow *flow, unsigned int node)
{

    struct css_style *style = getstyle(layout, node);
    int availw = flow->boxright - flow->boxleft;
    unsigned int collapsed = flow->collapsed;
    unsigned int fragments = layout->fragmentcount;
    int margin;
    int before;
    int clear;
    int top;

    flushline(layout, flow, 0);

    margin = collapse(flow->pending, collapse(resolve(&style->margin[CSS_TOP], availw), leadingmargin(layout, node, availw)));
    before = flow->y;
    top = (collapsed) ? flow->y : flow->y + margin;
    flow->collapsed = 0;
    layout->trailing = 0;

    clear = (style->clear) ? clearance(layout, style->clear, flow->y) : 0;

    if (style->clear)
        top = max(top, clear);

    if ((style->width.unit == CSS_UNIT_FIT || (getnode(layout, node)->tag == HTML_TAG_BUTTON && style->width.unit == CSS_UNIT_AUTO)) && !isreplaced(layout, node))
    {

        int width = measure(layout, node, availw);

        layout->forcenode = node;
        layout->forcewidth = width;

    }

    else if (style->width.unit == CSS_UNIT_MINCONTENT && !isreplaced(layout, node))
    {

        int width = min(measuremin(layout, node), availw);

        layout->forcenode = node;
        layout->forcewidth = width;

    }

    if (style->overflow || style->display == CSS_DISPLAY_TABLE)
    {

        struct band band = findband(layout, flow, top);
        unsigned int fragmentcount = layout->fragmentcount;
        unsigned int textcount = layout->textcount;
        unsigned int absolutecount = layout->absolutecount;
        unsigned int marker = layout->marker;
        int extent = layout->extent;
        int height = layoutblock(layout, node, band.left, top, band.right - band.left);
        unsigned int tries;

        for (tries = 0; tries < LAYOUT_FLOATS && flow->type == FLOW_NORMAL && !layout->measuring; tries++)
        {

            struct band span = findspan(layout, flow, top, top + max(height, 1));
            int outer = layout->boxes[node].w + min(resolve(&style->margin[CSS_LEFT], availw), 0) + min(resolve(&style->margin[CSS_RIGHT], availw), 0);
            unsigned int full = span.left == flow->boxleft && span.right == flow->boxright;
            unsigned int fits = full || (style->width.unit == CSS_UNIT_AUTO && span.right > span.left) || outer <= span.right - span.left;

            if (span.left == band.left && span.right == band.right && fits)
                break;

            if (!fits && span.below <= top)
                break;

            layout->fragmentcount = fragmentcount;
            layout->textcount = textcount;
            layout->absolutecount = absolutecount;
            layout->marker = marker;
            layout->extent = extent;

            if (fits)
            {

                band = span;

            }

            else
            {

                top = span.below;
                band = findband(layout, flow, top);

            }

            height = layoutblock(layout, node, band.left, top, band.right - band.left);

        }

        flow->y = top + height;

    }

    else
    {

        flow->y = top + layoutblock(layout, node, flow->boxleft, top, availw);

    }

    flow->pending = collapse(layout->trailing, resolve(&style->margin[CSS_BOTTOM], availw));

    if (flow->y == top && layout->fragmentcount == fragments && !collapsed && !flow->cleared && !style->clear && !style->overflow && style->display != CSS_DISPLAY_TABLE)
    {

        flow->y = before;
        flow->pending = collapse(margin, flow->pending);

    }

    else
    {

        flow->cleared = flow->y == top && style->clear && clear > before + margin;

    }

    fitline(layout, flow);

}

static void placefloat(struct layout *layout, struct flow *flow, unsigned int node)
{

    struct css_style *style = getstyle(layout, node);
    int availw = flow->boxright - flow->boxleft;
    int ml = resolve(&style->margin[CSS_LEFT], availw);
    int mr = resolve(&style->margin[CSS_RIGHT], availw);
    int mt = resolve(&style->margin[CSS_TOP], availw);
    int mb = resolve(&style->margin[CSS_BOTTOM], availw);
    int width;
    int outer;
    int height;
    int x;
    int y;
    struct band band;
    unsigned int tries;
    unsigned int sameline;
    unsigned int side;
    int extent = layout->extent;
    int start;

    width = measure(layout, node, availw);
    outer = ml + width + mr;

    sameline = (!style->clear || clearance(layout, style->clear, flow->y) == flow->y) && !isempty(layout, flow) && flow->x + outer <= flow->right && !(layout->floatcount > layout->floatbase && layout->floats[layout->floatcount - 1].top > flow->y);

    if (!isempty(layout, flow) && !sameline && flow->type == FLOW_NORMAL && flow->deferredcount < FLOWDEFERRED)
    {

        flow->deferred[flow->deferredcount++] = node;

        return;

    }

    if (!isempty(layout, flow) && !sameline)
        flushline(layout, flow, 0);

    side = (layout->measuring && !sameline) ? CSS_FLOAT_LEFT : style->floating;

    y = flow->y + max(flow->pending, 0);

    if (layout->floatcount > layout->floatbase)
        y = max(y, layout->floats[layout->floatcount - 1].top);

    if (style->clear)
        y = clearance(layout, style->clear, y);

    band = findband(layout, flow, y);

    for (tries = 0; tries < LAYOUT_FLOATS && band.right - band.left < outer && band.below != y; tries++)
    {

        y = band.below;
        band = findband(layout, flow, y);

    }

    x = (side == CSS_FLOAT_LEFT) ? band.left : band.right - outer;

    height = placesized(layout, node, x, y + mt, ml, mr, width);

    if (layout->floatcount < LAYOUT_FLOATS)
    {

        struct layout_float *current = &layout->floats[layout->floatcount++];

        current->left = x;
        current->right = x + outer;
        current->top = y;
        current->bottom = y + mt + height + mb;
        current->side = side;

    }

    start = (sameline && y == flow->y) ? flow->x : band.left;
    layout->extent = max(extent, start + outer);

    fitline(layout, flow);

}

static unsigned int isvisible(struct css_style *style)
{

    return style->display != CSS_DISPLAY_NONE && style->position != CSS_POSITION_ABSOLUTE && style->position != CSS_POSITION_FIXED;

}

static unsigned int iswebkitcentered(struct layout *layout, unsigned int node)
{

    struct css_style *style = getstyle(layout, node);
    unsigned int parent = getnode(layout, node)->parent;
    struct css_style *container = (parent) ? getstyle(layout, parent) : 0;

    return container && container->align == CSS_ALIGN_WEBKITCENTER && !container->flexbox && !container->gridbox && !style->floating && isvisible(style);

}

static int flexbaseline(struct layout *layout, unsigned int node, unsigned int fragmentstart)
{

    unsigned int child;
    unsigned int i;

    for (i = fragmentstart; i < layout->fragmentcount; i++)
    {

        if (layout->fragments[i].type == LAYOUT_FRAGMENT_TEXT)
            return layout->fragments[i].y + layout->fragments[i].ascent;

    }

    for (child = getnode(layout, node)->first; child; child = getnode(layout, child)->next)
    {

        if (getnode(layout, child)->type == HTML_NODE_ELEMENT && isvisible(getstyle(layout, child)) && layout->boxes[child].placed)
            return layout->boxes[child].y + layout->boxes[child].h;

    }

    return layout->boxes[node].y + layout->boxes[node].h + resolve(&getstyle(layout, node)->margin[CSS_BOTTOM], 0);

}

static unsigned int isabsolute(struct css_style *style)
{

    return style->display != CSS_DISPLAY_NONE && (style->position == CSS_POSITION_ABSOLUTE || style->position == CSS_POSITION_FIXED);

}

static void queueabsolute(struct layout *layout, unsigned int node, int x, int y)
{

    struct layout_absolute *absolute;

    if (layout->measuring)
        return;

    if (layout->absolutecount >= LAYOUT_ABSOLUTES)
    {

        layout->full = 1;

        return;

    }

    absolute = &layout->absolutes[layout->absolutecount++];
    absolute->node = node;
    absolute->parent = 0;
    absolute->gridded = 0;
    absolute->x = x;
    absolute->y = y;

}

static unsigned int isblank(struct layout *layout, unsigned int node)
{

    struct html_node *textnode = getnode(layout, node);
    unsigned int i;

    if (getstyle(layout, node)->display == CSS_DISPLAY_NONE)
        return 1;

    for (i = 0; i < textnode->length; i++)
    {

        if (!isspace(layout->document->text[textnode->text + i]))
            return 0;

    }

    return 1;

}

static unsigned int isopen(struct layout *layout, unsigned int node, unsigned int side)
{

    struct css_style *style = getstyle(layout, node);

    return !style->borderwidth[side] && !style->padding[side].value && !isroot(layout, node);

}

static int leadingmargin(struct layout *layout, unsigned int node, int availw)
{

    unsigned int child;

    if (!isopen(layout, node, CSS_TOP))
        return 0;

    for (child = getnode(layout, node)->first; child; child = getnode(layout, child)->next)
    {

        struct html_node *element = getnode(layout, child);
        struct css_style *style;

        if (element->type == HTML_NODE_TEXT && !isblank(layout, child))
            return 0;

        if (element->type != HTML_NODE_ELEMENT)
            continue;

        style = getstyle(layout, child);

        if (!isvisible(style) || style->floating)
            continue;

        if (style->display == CSS_DISPLAY_INLINE)
            return leadingmargin(layout, child, availw);

        if (style->display == CSS_DISPLAY_INLINEBLOCK || style->clear)
            return 0;

        return collapse(resolve(&style->margin[CSS_TOP], availw), leadingmargin(layout, child, availw));

    }

    return 0;

}

static void layoutnode(struct layout *layout, struct flow *flow, unsigned int node)
{

    struct html_node *element = getnode(layout, node);
    struct css_style *style;

    if (element->type == HTML_NODE_TEXT)
    {

        if ((flow->type == FLOW_NORMAL || !isblank(layout, node)) && getstyle(layout, element->parent)->fontsize && getstyle(layout, node)->display != CSS_DISPLAY_NONE)
            addtext(layout, flow, node);

        return;

    }

    if (element->type != HTML_NODE_ELEMENT)
        return;

    style = getstyle(layout, node);

    if (isabsolute(style))
    {

        queueabsolute(layout, node, flow->x, flow->y + ((isempty(layout, flow)) ? flow->pending : 0));

        return;

    }

    if (!isvisible(style))
        return;

    if (element->tag == HTML_TAG_BR)
    {

        flushline(layout, flow, 1);

        if (style->clear)
        {

            flow->y = clearance(layout, style->clear, flow->y);

            fitline(layout, flow);

        }

        return;

    }

    if (flow->type == FLOW_FLEXROW)
    {

        placeatomic(layout, flow, node);

        return;

    }

    if (flow->type == FLOW_FLEXCOLUMN)
    {

        layoutblockchild(layout, flow, node);

        return;

    }

    if (style->floating)
    {

        placefloat(layout, flow, node);

        return;

    }

    switch (style->display)
    {

    case CSS_DISPLAY_INLINE:
        if (isreplaced(layout, node))
            placeatomic(layout, flow, node);
        else
            layoutinline(layout, flow, node);

        break;

    case CSS_DISPLAY_INLINEBLOCK:
        placeatomic(layout, flow, node);

        break;

    default:
        layoutblockchild(layout, flow, node);

        break;

    }

}

static unsigned int countprevious(struct layout *layout, unsigned int node)
{

    unsigned int count = 1;
    unsigned int prev;

    for (prev = getnode(layout, node)->prev; prev; prev = getnode(layout, prev)->prev)
    {

        if (getnode(layout, prev)->type == HTML_NODE_ELEMENT && getstyle(layout, prev)->display == CSS_DISPLAY_LISTITEM)
        {

            char *value = html_getattribute(layout->document, prev, "value");

            if (value)
                return count + (unsigned int)cstring_read_value(value, cstring_length(value), 10);

            count++;

        }

    }

    return count;

}

static unsigned int writeroman(char *text, unsigned int number, unsigned int upper)
{

    unsigned int length = 0;
    unsigned int i;

    for (i = 0; i < ROMANS; i++)
    {

        while (number >= romanvalues[i])
        {

            unsigned int k;

            for (k = 0; romannames[i][k]; k++)
                text[length++] = (upper) ? romannames[i][k] - 'a' + 'A' : romannames[i][k];

            number -= romanvalues[i];

        }

    }

    return length;

}

static unsigned int writealpha(char *text, unsigned int number, unsigned int upper)
{

    char reversed[ALPHADIGITS];
    unsigned int count = 0;
    unsigned int length = 0;

    while (number && count < ALPHADIGITS)
    {

        reversed[count++] = ((upper) ? 'A' : 'a') + (number - 1) % 26;
        number = (number - 1) / 26;

    }

    while (count)
        text[length++] = reversed[--count];

    return length;

}

static unsigned int countitems(struct layout *layout, unsigned int parent)
{

    unsigned int count = 0;
    unsigned int child;

    for (child = getnode(layout, parent)->first; child; child = getnode(layout, child)->next)
    {

        if (getnode(layout, child)->type == HTML_NODE_ELEMENT && getstyle(layout, child)->display == CSS_DISPLAY_LISTITEM)
            count++;

    }

    return count;

}

static unsigned int writemarker(char *text, unsigned int number, unsigned int liststyle)
{

    unsigned int length;

    if ((liststyle == CSS_LIST_LOWERROMAN || liststyle == CSS_LIST_UPPERROMAN) && number >= 1 && number < 4000)
        length = writeroman(text, number, liststyle == CSS_LIST_UPPERROMAN);
    else if ((liststyle == CSS_LIST_LOWERALPHA || liststyle == CSS_LIST_UPPERALPHA) && number >= 1)
        length = writealpha(text, number, liststyle == CSS_LIST_UPPERALPHA);
    else if (liststyle == CSS_LIST_DECIMALZERO && number < 10)
        length = cstring_write_fmt(text, MARKERSIZE - 1, 0, "0%u", &number);
    else
        length = cstring_write_fmt(text, MARKERSIZE - 1, 0, "%u", &number);

    text[length++] = '.';

    return length;

}

static int setmarker(struct layout *layout, unsigned int node, int x, int y)
{

    struct css_style *style = getstyle(layout, node);
    struct metrics metrics = getmetrics(layout, style);
    unsigned int index = NONE;

    if (style->liststyle >= CSS_LIST_DECIMAL && style->liststyle <= CSS_LIST_DECIMALZERO)
    {

        unsigned int parent = getnode(layout, node)->parent;
        char *start = (parent) ? html_getattribute(layout->document, parent, "start") : 0;
        char *value = html_getattribute(layout->document, node, "value");
        unsigned int reversed = parent && html_getattribute(layout->document, parent, "reversed");
        unsigned int base = (start) ? cstring_read_value(start, cstring_length(start), 10) : (reversed) ? countitems(layout, parent) : 1;
        unsigned int number = (value) ? cstring_read_value(value, cstring_length(value), 10) : (reversed) ? base + 1 - countprevious(layout, node) : base - 1 + countprevious(layout, node);
        char text[MARKERSIZE];
        unsigned int length = writemarker(text, number, style->liststyle);

        index = addgenerated(layout, node, text, length, &metrics, x, y);

    }

    else
    {

        index = addfragment(layout, node, LAYOUT_FRAGMENT_MARKER, style->liststyle, 0, &metrics, x, y, (style->liststyle >= CSS_LIST_DISCLOSURECLOSED) ? (int)style->fontsize * 5 / 8 + 2 : metrics.glyphheight / 3 + 2);

    }

    if (index != NONE)
    {

        struct layout_fragment *fragment = &layout->fragments[index];

        fragment->x = (style->listinside) ? x : x - fragment->w - metrics.space;
        layout->marker = index + 1;
        layout->markerdepth = layout->atomicdepth;

        if (style->listinside)
            return (style->liststyle >= CSS_LIST_DECIMAL && style->liststyle <= CSS_LIST_DECIMALZERO) ? fragment->w + metrics.space : (style->liststyle >= CSS_LIST_DISCLOSURECLOSED) ? (int)style->fontsize + 1 : (int)style->fontsize * 4 / 3 + 1;

    }

    return 0;

}

static void initflow(struct layout *layout, struct flow *flow, unsigned int node, int left, int right, int top)
{

    struct css_style *style = getstyle(layout, node);

    flow->wrapline = 0;
    flow->boxleft = left;
    flow->boxright = right;
    flow->left = left;
    flow->right = right;
    flow->x = left;
    flow->y = top;
    flow->pending = 0;
    flow->itemstart = layout->itemcount;
    flow->space = 0;
    flow->collapsed = 0;
    flow->cleared = 0;
    flow->node = node;
    flow->type = FLOW_NORMAL;
    flow->deferredcount = 0;

    if (style->flexbox)
        flow->type = (style->column) ? FLOW_FLEXCOLUMN : FLOW_FLEXROW;

    if (flow->type == FLOW_NORMAL && !(layout->measuring && style->indent.unit == CSS_UNIT_PERCENT))
        flow->x += resolve(&style->indent, right - left);

    fitline(layout, flow);

}

static unsigned int iscell(struct layout *layout, unsigned int node)
{

    return getnode(layout, node)->type == HTML_NODE_ELEMENT && isvisible(getstyle(layout, node));

}

static unsigned int getspan(struct layout *layout, unsigned int node, unsigned int limit)
{

    char *colspan = html_getattribute(layout->document, node, "colspan");
    unsigned int span = (colspan) ? cstring_read_value(colspan, cstring_length(colspan), 10) : 1;

    return (span < 1) ? 1 : (span > limit) ? limit : span;

}

static int measuremin(struct layout *layout, unsigned int node)
{

    int width;

    layout->minimum++;
    width = measure(layout, node, 0);
    layout->minimum--;

    return width;

}

static unsigned int isrow(struct layout *layout, unsigned int node)
{

    struct css_style *style = getstyle(layout, node);
    unsigned int cells = 0;
    unsigned int child;

    if (style->display == CSS_DISPLAY_ROW)
        return 1;

    if (style->display != CSS_DISPLAY_TABLE)
        return 0;

    for (child = getnode(layout, node)->first; child; child = getnode(layout, child)->next)
    {

        unsigned int display = (iscell(layout, child)) ? getstyle(layout, child)->display : CSS_DISPLAY_NONE;

        if (display == CSS_DISPLAY_ROW || display == CSS_DISPLAY_ROWGROUP)
            return 0;

        cells += display == CSS_DISPLAY_CELL;

    }

    return cells > 0;

}

static unsigned int hostscells(struct layout *layout, unsigned int node)
{

    struct css_style *style = getstyle(layout, node);
    unsigned int cells = 0;
    unsigned int child;

    if (style->display != CSS_DISPLAY_BLOCK || style->flexbox || style->gridbox || isreplaced(layout, node))
        return 0;

    for (child = getnode(layout, node)->first; child; child = getnode(layout, child)->next)
    {

        if (getnode(layout, child)->type == HTML_NODE_TEXT && !isblank(layout, child))
            return 0;

        if (!iscell(layout, child))
            continue;

        if (getstyle(layout, child)->display != CSS_DISPLAY_CELL)
            return 0;

        cells++;

    }

    return cells > 0;

}

static void measurerow(struct layout *layout, unsigned int row, struct columns *columns, int minwidths[COLUMNS], int maxwidths[COLUMNS], int fixed[COLUMNS], int availw)
{

    unsigned int column = 0;
    unsigned int first = !columns->count;
    int right = 0;
    unsigned int cell;

    for (cell = getnode(layout, row)->first; cell && column < COLUMNS; cell = getnode(layout, cell)->next)
    {

        struct css_style *style;
        unsigned int span;

        if (!iscell(layout, cell))
            continue;

        style = getstyle(layout, cell);
        span = getspan(layout, cell, COLUMNS - column);

        if (first && columns->collapse && column)
            columns->shared += min(right, style->borderwidth[CSS_LEFT]);

        right = style->borderwidth[CSS_RIGHT];

        if (span == 1)
        {

            maxwidths[column] = max(maxwidths[column], measure(layout, cell, MEASUREWIDTH));
            minwidths[column] = max(minwidths[column], measuremin(layout, cell));

            if (style->width.unit == CSS_UNIT_PX || style->width.unit == CSS_UNIT_PERCENT)
                fixed[column] = max(fixed[column], resolve(&style->width, availw) + ((style->borderbox) ? 0 : style->borderwidth[CSS_LEFT] + style->borderwidth[CSS_RIGHT] + resolve(&style->padding[CSS_LEFT], availw) + resolve(&style->padding[CSS_RIGHT], availw)));

        }

        column += span;

    }

    columns->count = (column > columns->count) ? column : columns->count;

}

static unsigned int istagged(struct layout *layout, unsigned int node, char *name)
{

    return getnode(layout, node)->type == HTML_NODE_ELEMENT && cstring_match(html_getstring(layout->document, getnode(layout, node)->name), name);

}

static void setfixed(struct columns *columns, int widths[COLUMNS], unsigned int column, unsigned int span, int width)
{

    unsigned int i;

    for (i = column; i < column + span && i < COLUMNS; i++)
    {

        if (widths[i] < 0)
            widths[i] = width / (int)span;

    }

    if (column + span > columns->count)
        columns->count = (column + span < COLUMNS) ? column + span : COLUMNS;

}

static unsigned int addcolumns(struct layout *layout, unsigned int node, struct columns *columns, int widths[COLUMNS], unsigned int column, int availw)
{

    struct css_style *style = getstyle(layout, node);
    char *spanattr = html_getattribute(layout->document, node, "span");
    unsigned int span = (spanattr && cstring_isdigit(spanattr[0])) ? cstring_read_value(spanattr, cstring_length(spanattr), 10) : 1;
    int width = (style->width.unit == CSS_UNIT_PX || style->width.unit == CSS_UNIT_PERCENT) ? resolve(&style->width, availw) : -1;
    unsigned int i;

    span = (span) ? span : 1;
    span = (span < COLUMNS - column) ? span : COLUMNS - column;

    for (i = column; i < column + span; i++)
        widths[i] = width;

    if (column + span > columns->count)
        columns->count = column + span;

    return column + span;

}

static int fixedcolumns(struct layout *layout, unsigned int node, struct columns *columns, int availw)
{

    int widths[COLUMNS];
    unsigned int row = 0;
    unsigned int column = 0;
    unsigned int unset = 0;
    int sum = 0;
    int space;
    int total;
    unsigned int child;
    unsigned int i;

    for (i = 0; i < COLUMNS; i++)
        widths[i] = -1;

    for (child = getnode(layout, node)->first; child && column < COLUMNS; child = getnode(layout, child)->next)
    {

        unsigned int col;
        unsigned int cols = 0;

        if (istagged(layout, child, "col"))
            column = addcolumns(layout, child, columns, widths, column, availw);

        if (!istagged(layout, child, "colgroup"))
            continue;

        for (col = getnode(layout, child)->first; col && column < COLUMNS; col = getnode(layout, col)->next)
        {

            if (istagged(layout, col, "col"))
            {

                column = addcolumns(layout, col, columns, widths, column, availw);
                cols++;

            }

        }

        if (!cols)
            column = addcolumns(layout, child, columns, widths, column, availw);

    }

    for (child = getnode(layout, node)->first; child && !row; child = getnode(layout, child)->next)
    {

        unsigned int display = (iscell(layout, child)) ? getstyle(layout, child)->display : CSS_DISPLAY_NONE;

        if (display == CSS_DISPLAY_ROW)
            row = child;

        if (display != CSS_DISPLAY_ROWGROUP)
            continue;

        for (row = getnode(layout, child)->first; row; row = getnode(layout, row)->next)
        {

            if (iscell(layout, row) && getstyle(layout, row)->display == CSS_DISPLAY_ROW)
                break;

        }

    }

    column = 0;

    for (child = (row) ? getnode(layout, row)->first : 0; child && column < COLUMNS; child = getnode(layout, child)->next)
    {

        struct css_style *style;
        unsigned int span;
        int width;

        if (!iscell(layout, child))
            continue;

        style = getstyle(layout, child);
        span = getspan(layout, child, COLUMNS - column);
        width = (style->width.unit == CSS_UNIT_PX || style->width.unit == CSS_UNIT_PERCENT) ? resolve(&style->width, availw) + ((style->borderbox) ? 0 : style->borderwidth[CSS_LEFT] + style->borderwidth[CSS_RIGHT] + resolve(&style->padding[CSS_LEFT], availw) + resolve(&style->padding[CSS_RIGHT], availw)) : -1;

        if (width >= 0)
            setfixed(columns, widths, column, span, width);
        else if (column + span > columns->count)
            columns->count = (column + span < COLUMNS) ? column + span : COLUMNS;

        column += span;

    }

    if (!columns->count)
        return 0;

    for (i = 0; i < columns->count; i++)
    {

        if (widths[i] < 0)
            unset++;
        else
            sum += widths[i];

    }

    space = max(availw - columns->spacing * ((int)columns->count + 1), 0);

    for (i = 0; i < columns->count; i++)
    {

        if (widths[i] < 0)
            columns->widths[i] = max(space - sum, 0) / (int)unset;
        else if (!unset && sum < space)
            columns->widths[i] = (sum) ? widths[i] + (space - sum) * widths[i] / sum : space / (int)columns->count;
        else
            columns->widths[i] = widths[i];

    }

    total = columns->spacing * ((int)columns->count + 1);

    for (i = 0; i < columns->count; i++)
        total += columns->widths[i];

    return total;

}

static int computecolumns(struct layout *layout, unsigned int node, struct columns *columns, int availw, unsigned int stretch)
{

    int minwidths[COLUMNS];
    int maxwidths[COLUMNS];
    int fixed[COLUMNS];
    int total = 0;
    int least = 0;
    int fixedtotal = 0;
    int space;
    unsigned int child;
    unsigned int i;

    buffer_clear(minwidths, sizeof (int) * COLUMNS);
    buffer_clear(maxwidths, sizeof (int) * COLUMNS);
    buffer_clear(fixed, sizeof (int) * COLUMNS);

    columns->count = 0;
    columns->collapse = getstyle(layout, node)->collapse;
    columns->spacing = (columns->collapse) ? 0 : getstyle(layout, node)->spacing;
    columns->overlap = 0;
    columns->shared = 0;

    if (getstyle(layout, node)->tablefixed && getstyle(layout, node)->display == CSS_DISPLAY_TABLE && stretch)
        return fixedcolumns(layout, node, columns, availw);

    if (isrow(layout, node) || hostscells(layout, node))
    {

        measurerow(layout, node, columns, minwidths, maxwidths, fixed, availw);

    }

    else
    {

        for (child = getnode(layout, node)->first; child; child = getnode(layout, child)->next)
        {

            unsigned int display;
            unsigned int row;

            if (!iscell(layout, child))
                continue;

            display = getstyle(layout, child)->display;

            if (display == CSS_DISPLAY_ROW)
                measurerow(layout, child, columns, minwidths, maxwidths, fixed, availw);

            if (display == CSS_DISPLAY_ROWGROUP)
            {

                for (row = getnode(layout, child)->first; row; row = getnode(layout, row)->next)
                {

                    if (iscell(layout, row) && getstyle(layout, row)->display == CSS_DISPLAY_ROW)
                        measurerow(layout, row, columns, minwidths, maxwidths, fixed, availw);

                }

            }

        }

    }

    if (!columns->count)
        return 0;

    space = max(availw - columns->spacing * ((int)columns->count + 1), 0) + columns->shared;

    for (i = 0; i < columns->count; i++)
    {

        minwidths[i] = min(minwidths[i], maxwidths[i]);

        if (fixed[i])
        {

            fixed[i] = max(fixed[i], minwidths[i]);
            fixedtotal += fixed[i];

        }

        else
        {

            total += maxwidths[i];
            least += minwidths[i];

        }

    }

    for (i = 0; i < columns->count; i++)
    {

        if (fixed[i])
            columns->widths[i] = (fixedtotal > space) ? max(fixed[i] * space / fixedtotal, minwidths[i]) : fixed[i];
        else if (total <= space - fixedtotal)
            columns->widths[i] = maxwidths[i];
        else if (least >= space - fixedtotal)
            columns->widths[i] = minwidths[i];
        else
            columns->widths[i] = minwidths[i] + (maxwidths[i] - minwidths[i]) * (space - fixedtotal - least) / (total - least);

    }

    total = 0;

    for (i = 0; i < columns->count; i++)
        total += columns->widths[i];

    if (stretch && total < space)
    {

        unsigned int autos = 0;
        int weight = 0;
        int extra = space - total;

        for (i = 0; i < columns->count; i++)
        {

            if (!fixed[i])
            {

                autos++;
                weight += maxwidths[i];

            }

        }

        for (i = 0; i < columns->count; i++)
        {

            if (!autos)
                columns->widths[i] += extra / (int)columns->count;
            else if (!fixed[i])
                columns->widths[i] += (weight) ? extra * maxwidths[i] / weight : extra / (int)autos;

        }

    }

    total = columns->spacing * ((int)columns->count + 1) - columns->shared;

    for (i = 0; i < columns->count; i++)
        total += columns->widths[i];

    return total;

}

static int rowborder(struct layout *layout, unsigned int row, unsigned int side)
{

    int width = 0;
    unsigned int cell;

    for (cell = getnode(layout, row)->first; cell; cell = getnode(layout, cell)->next)
    {

        if (iscell(layout, cell))
            width = max(width, getstyle(layout, cell)->borderwidth[side]);

    }

    return width;

}

static void layoutrow(struct layout *layout, struct flow *flow, unsigned int row, struct columns *columns)
{

    struct layout_box *box = &layout->boxes[row];
    struct cell cells[COLUMNS];
    unsigned int count = 0;
    unsigned int column = 0;
    int x = flow->left + columns->spacing;
    int rowheight = 0;
    int shared = 0;
    unsigned int cell;
    unsigned int i;

    flushline(layout, flow, 0);

    flow->y += max(flow->pending, 0);
    flow->pending = 0;
    box->placed = 1;
    box->x = flow->left;
    box->y = flow->y + columns->spacing;
    box->w = flow->right - flow->left;

    if (columns->collapse)
        box->y -= min(columns->overlap, rowborder(layout, row, CSS_TOP));

    columns->overlap = 0;

    for (cell = getnode(layout, row)->first; cell && column < columns->count && count < COLUMNS; cell = getnode(layout, cell)->next)
    {

        unsigned int span;
        int width = 0;
        int top = 0;

        if (!iscell(layout, cell))
            continue;

        span = getspan(layout, cell, columns->count - column);

        for (i = column; i < column + span; i++)
            width += columns->widths[i];

        width += columns->spacing * ((int)span - 1);
        cells[count].margins = 0;

        if (getstyle(layout, cell)->display != CSS_DISPLAY_CELL)
        {

            top = resolve(&getstyle(layout, cell)->margin[CSS_TOP], width);
            cells[count].margins = top + resolve(&getstyle(layout, cell)->margin[CSS_BOTTOM], width);

        }

        if (columns->collapse)
            x -= min(shared, getstyle(layout, cell)->borderwidth[CSS_LEFT]);

        cells[count].node = cell;
        cells[count].fragmentstart = layout->fragmentcount;

        if (getstyle(layout, cell)->display == CSS_DISPLAY_CELL)
        {

            layout->forcenode = cell;
            layout->forcewidth = width;

        }

        cells[count].height = layoutblock(layout, cell, x, box->y + top, width) + cells[count].margins;
        cells[count].natural = layout->natural + cells[count].margins;
        cells[count].fragmentend = layout->fragmentcount;
        rowheight = max(rowheight, cells[count].height);
        x += width + columns->spacing;
        shared = getstyle(layout, cell)->borderwidth[CSS_RIGHT];
        column += span;
        count++;

    }

    for (i = 0; i < count; i++)
    {

        struct layout_box *cellbox = &layout->boxes[cells[i].node];
        unsigned int valign = getstyle(layout, cells[i].node)->valign;
        int space = rowheight - cells[i].natural;

        if (valign == CSS_VALIGN_MIDDLE || valign == CSS_VALIGN_BOTTOM)
            translate(layout, cells[i].node, cells[i].fragmentstart, cells[i].fragmentend, 0, (valign == CSS_VALIGN_MIDDLE) ? space / 2 : space, 0);

        cellbox->h = rowheight - cells[i].margins;

    }

    box->h = rowheight;
    flow->y = box->y + rowheight;
    columns->overlap = min(rowborder(layout, row, CSS_BOTTOM), rowheight);

}

static unsigned int tablepass(struct layout *layout, unsigned int node)
{

    unsigned int tag = getnode(layout, node)->tag;

    return (tag == HTML_TAG_THEAD) ? 0 : (tag == HTML_TAG_TFOOT) ? 2 : 1;

}

static void layouttablepass(struct layout *layout, struct flow *flow, unsigned int table, struct columns *columns, unsigned int pass)
{

    unsigned int child;

    for (child = getnode(layout, table)->first; child; child = getnode(layout, child)->next)
    {

        unsigned int display;

        if (!iscell(layout, child) || tablepass(layout, child) != pass)
            continue;

        display = getstyle(layout, child)->display;

        if (display == CSS_DISPLAY_ROW)
        {

            layoutrow(layout, flow, child, columns);

        }

        else if (display == CSS_DISPLAY_ROWGROUP)
        {

            struct layout_box *box = &layout->boxes[child];
            unsigned int row;

            flushline(layout, flow, 0);

            box->placed = 1;
            box->x = flow->left;
            box->y = flow->y;
            box->w = flow->right - flow->left;

            for (row = getnode(layout, child)->first; row; row = getnode(layout, row)->next)
            {

                if (iscell(layout, row) && getstyle(layout, row)->display == CSS_DISPLAY_ROW)
                    layoutrow(layout, flow, row, columns);

            }

            box->h = flow->y - box->y;

        }

        else
        {

            layoutnode(layout, flow, child);

        }

    }

}

static void layouttable(struct layout *layout, struct flow *flow, unsigned int table, struct columns *columns)
{

    layouttablepass(layout, flow, table, columns, 0);
    layouttablepass(layout, flow, table, columns, 1);
    layouttablepass(layout, flow, table, columns, 2);
    flushline(layout, flow, 0);

    flow->y += columns->spacing;

}

static unsigned int hastext(struct layout *layout, unsigned int node)
{

    unsigned int child;

    for (child = getnode(layout, node)->first; child; child = getnode(layout, child)->next)
    {

        if (getnode(layout, child)->type == HTML_NODE_TEXT && !isblank(layout, child))
            return 1;

    }

    return 0;

}

static unsigned int hostsrows(struct layout *layout, unsigned int node)
{

    struct css_style *style = getstyle(layout, node);
    unsigned int child;

    if (style->display != CSS_DISPLAY_BLOCK || style->flexbox || hastext(layout, node))
        return 0;

    for (child = getnode(layout, node)->first; child; child = getnode(layout, child)->next)
    {

        unsigned int display = (iscell(layout, child)) ? getstyle(layout, child)->display : CSS_DISPLAY_NONE;

        if (display == CSS_DISPLAY_ROW || display == CSS_DISPLAY_ROWGROUP)
            return 1;

    }

    return 0;

}

static unsigned int getalign(struct css_style *container, struct css_style *style)
{

    return (style->alignself == CSS_FLEX_AUTO) ? container->alignitems : style->alignself;

}

static int padded(struct css_style *style, int availw)
{

    return style->borderwidth[CSS_LEFT] + style->borderwidth[CSS_RIGHT] + resolve(&style->padding[CSS_LEFT], availw) + resolve(&style->padding[CSS_RIGHT], availw);

}

static int clampsize(struct css_style *style, int size, int availw)
{

    int extra = (style->borderbox) ? 0 : padded(style, availw);

    if (style->minwidth.unit == CSS_UNIT_PX || style->minwidth.unit == CSS_UNIT_PERCENT)
        size = max(size, resolve(&style->minwidth, availw) + extra);

    if (style->maxwidth.unit == CSS_UNIT_PX || style->maxwidth.unit == CSS_UNIT_PERCENT)
        size = min(size, resolve(&style->maxwidth, availw) + extra);

    return max(size, 0);

}

static int basesize(struct layout *layout, unsigned int node, int availw, unsigned int usebasis)
{

    struct css_style *style = getstyle(layout, node);
    int extra = (style->borderbox) ? 0 : padded(style, availw);
    int size;

    if (usebasis && (style->basis.unit == CSS_UNIT_PX || style->basis.unit == CSS_UNIT_PERCENT))
        size = resolve(&style->basis, availw) + extra;
    else if (usebasis && style->basis.unit == CSS_UNIT_MINCONTENT)
        size = measuremin(layout, node);
    else if (haswidth(layout, node) && !isreplaced(layout, node))
        size = resolve(&style->width, availw) + extra;
    else
        size = measure(layout, node, availw);

    return clampsize(style, size, availw);

}

static unsigned int isflexitem(struct layout *layout, unsigned int node)
{

    struct html_node *element = getnode(layout, node);

    if (element->type == HTML_NODE_TEXT)
    {

        unsigned int text;

        if (element->prev && getnode(layout, element->prev)->type == HTML_NODE_TEXT)
            return 0;

        for (text = node; text && getnode(layout, text)->type == HTML_NODE_TEXT; text = getnode(layout, text)->next)
        {

            if (!isblank(layout, text))
                return 1;

        }

        return 0;

    }

    return element->type == HTML_NODE_ELEMENT && element->tag != HTML_TAG_BR && isvisible(getstyle(layout, node));

}

static unsigned int isordered(struct layout *layout, unsigned int node)
{

    unsigned int child;

    if (getstyle(layout, node)->reverse)
        return 1;

    for (child = getnode(layout, node)->first; child; child = getnode(layout, child)->next)
    {

        if (isflexitem(layout, child) && getstyle(layout, child)->order)
            return 1;

    }

    return 0;

}

static unsigned int follows(struct layout *layout, unsigned int a, unsigned int b, unsigned int reverse)
{

    int ordera = getstyle(layout, a)->order;
    int orderb = getstyle(layout, b)->order;

    if (ordera != orderb)
        return (reverse) ? ordera < orderb : ordera > orderb;

    return (reverse) ? a < b : a > b;

}

static unsigned int iscontents(struct layout *layout, unsigned int node)
{

    return getnode(layout, node)->type == HTML_NODE_ELEMENT && getstyle(layout, node)->contents;

}

static unsigned int flatafter(struct layout *layout, unsigned int node, unsigned int current)
{

    while (current && current != node)
    {

        if (getnode(layout, current)->next)
            return getnode(layout, current)->next;

        current = getnode(layout, current)->parent;

    }

    return 0;

}

static unsigned int flatnext(struct layout *layout, unsigned int node, unsigned int prev)
{

    unsigned int child = (prev) ? flatafter(layout, node, prev) : getnode(layout, node)->first;

    while (child && iscontents(layout, child))
        child = (getnode(layout, child)->first) ? getnode(layout, child)->first : flatafter(layout, node, child);

    return child;

}

static unsigned int nextitem(struct layout *layout, unsigned int node, unsigned int prev, unsigned int ordered)
{

    unsigned int reverse = getstyle(layout, node)->reverse;
    unsigned int best = 0;
    unsigned int child;

    if (!ordered)
    {

        child = flatnext(layout, node, prev);

        while (child && !isflexitem(layout, child))
            child = flatnext(layout, node, child);

        return child;

    }

    for (child = flatnext(layout, node, 0); child; child = flatnext(layout, node, child))
    {

        if (!isflexitem(layout, child) || (prev && !follows(layout, child, prev, reverse)))
            continue;

        if (!best || follows(layout, best, child, reverse))
            best = child;

    }

    return best;

}

static int placeflexitem(struct layout *layout, struct layout_flexitem *item, int x, int y)
{

    item->fragmentstart = layout->fragmentcount;
    item->height = placesized(layout, item->node, x, y + item->mt, item->ml, item->mr, item->size);
    item->fragmentend = layout->fragmentcount;

    return item->ml + layout->boxes[item->node].w + item->mr;

}

static void alignflexitem(struct layout *layout, struct layout_flexitem *item, unsigned int align, int space, unsigned int horizontal)
{

    struct css_style *style = getstyle(layout, item->node);
    int delta = (align == CSS_FLEX_CENTER) ? half(space) : (align == CSS_FLEX_END) ? space : 0;

    if (!space || (space < 0 && !delta && (align != CSS_FLEX_STRETCH || horizontal)))
        return;

    if (align == CSS_FLEX_STRETCH && !horizontal && (style->height.unit == CSS_UNIT_AUTO || (style->height.unit == CSS_UNIT_PERCENT && !layout->boxes[item->node].definite)) && !isreplaced(layout, item->node))
        layout->boxes[item->node].h += space;
    else if (delta)
        translate(layout, item->node, item->fragmentstart, item->fragmentend, (horizontal) ? delta : 0, (horizontal) ? 0 : delta, 1);

}

static int minimumsize(struct layout *layout, unsigned int node, int availw)
{

    struct css_style *style = getstyle(layout, node);
    int size;

    if (style->minwidth.unit != CSS_UNIT_AUTO)
        return resolve(&style->minwidth, availw) + ((style->borderbox) ? 0 : padded(style, availw));

    if (style->overflow)
        return 0;

    if (isreplaced(layout, node))
    {

        size = measuremin(layout, node);

    }

    else
    {

        unsigned int autonode = layout->autonode;

        layout->autonode = node;
        size = measuremin(layout, node);
        layout->autonode = autonode;

    }

    if (haswidth(layout, node) && !isreplaced(layout, node))
        size = min(size, resolve(&style->width, availw) + ((style->borderbox) ? 0 : padded(style, availw)));

    return size;

}

static unsigned int flexweight(struct layout *layout, struct layout_flexitem *item, int free, unsigned int column, int availw)
{

    struct css_style *style = getstyle(layout, item->node);
    int edges = (column) ? style->borderwidth[CSS_TOP] + style->borderwidth[CSS_BOTTOM] + resolve(&style->padding[CSS_TOP], availw) + resolve(&style->padding[CSS_BOTTOM], availw) : padded(style, availw);

    if (free > 0)
        return style->grow;

    return style->shrink * (unsigned int)max(item->main - edges, 0) / 100;

}

static void flexdistribute(struct layout *layout, unsigned int start, unsigned int end, int free, unsigned int column, int availw)
{

    unsigned int i;

    while (free)
    {

        unsigned int total = 0;
        unsigned int violated = 0;
        int remaining = free;

        for (i = start; i < end; i++)
        {

            struct layout_flexitem *item = &layout->flexitems[i];

            if (!item->frozen)
                total += flexweight(layout, item, free, column, availw);

        }

        if (!total)
            break;

        for (i = start; i < end; i++)
        {

            struct layout_flexitem *item = &layout->flexitems[i];
            unsigned int weight = flexweight(layout, item, free, column, availw);

            if (!item->frozen && item->main + free * (int)(weight * 1024 / total) / 1024 < item->minimum)
            {

                remaining -= item->minimum - item->main;
                item->main = item->minimum;
                item->frozen = 1;
                violated = 1;

            }

            else if (!item->frozen && free > 0 && item->main + free * (int)(weight * 1024 / total) / 1024 > item->maximum)
            {

                remaining -= max(item->maximum - item->main, 0);
                item->main = max(item->maximum, item->main);
                item->frozen = 1;
                violated = 1;

            }

        }

        if (violated)
        {

            free = remaining;

            continue;

        }

        if (total <= 0x7FFFFFFF / (unsigned int)((free > 0) ? free : -free))
        {

            unsigned int cumulative = 0;
            int given = 0;

            for (i = start; i < end; i++)
            {

                struct layout_flexitem *item = &layout->flexitems[i];
                    int share;

                if (item->frozen)
                    continue;

                cumulative += flexweight(layout, item, free, column, availw);
                share = free * (int)cumulative / (int)total - given;
                given += share;
                item->main += share;

            }

        }

        else
        {

            for (i = start; i < end; i++)
            {

                struct layout_flexitem *item = &layout->flexitems[i];
                    unsigned int weight = flexweight(layout, item, free, column, availw);

                if (!item->frozen)
                    item->main = item->main + free * (int)(weight * 1024 / total) / 1024;

            }

        }

        break;

    }

    for (i = start; i < end; i++)
        layout->flexitems[i].main = max(layout->flexitems[i].main, max(layout->flexitems[i].minimum, 0));

}

static void flexsizes(struct layout *layout, unsigned int start, unsigned int end, int free, int availw)
{

    unsigned int i;

    for (i = start; i < end; i++)
    {

        struct layout_flexitem *item = &layout->flexitems[i];
        struct css_style *style = getstyle(layout, item->node);

        item->frozen = 0;
        item->minimum = (free < 0 || style->basis.unit == CSS_UNIT_PX || style->basis.unit == CSS_UNIT_PERCENT) ? minimumsize(layout, item->node, availw) : 0;
        item->maximum = (style->maxwidth.unit == CSS_UNIT_PX || style->maxwidth.unit == CSS_UNIT_PERCENT) ? resolve(&style->maxwidth, availw) + ((style->borderbox) ? 0 : padded(style, availw)) : 0x7FFFFFFF;

    }

    for (i = start; i < end; i++)
        layout->flexitems[i].main = layout->flexitems[i].size;

    flexdistribute(layout, start, end, free, 0, availw);

    for (i = start; i < end; i++)
        layout->flexitems[i].size = layout->flexitems[i].main;

}

static int flexminimum(struct layout *layout, unsigned int node, int availw)
{

    return max(resolveheight(layout, node, &getstyle(layout, node)->minheight, availw), 0);

}

static unsigned int isfield(struct layout *layout, unsigned int node)
{

    unsigned int tag = getnode(layout, node)->tag;

    return (tag == HTML_TAG_INPUT && !ischeckable(layout, node)) || tag == HTML_TAG_SELECT || tag == HTML_TAG_TEXTAREA;

}

static unsigned int isstretched(struct layout *layout, struct css_style *container, struct layout_flexitem *item)
{

    struct css_style *style = getstyle(layout, item->node);

    return (getalign(container, style) == CSS_FLEX_STRETCH || style->minheight.unit == CSS_UNIT_STRETCH) && style->height.unit == CSS_UNIT_AUTO && (!isreplaced(layout, item->node) || isfield(layout, item->node));

}

static unsigned int isrelative(struct css_length *length)
{

    return length->unit == CSS_UNIT_PERCENT || length->unit == CSS_UNIT_STRETCH;

}

static unsigned int haspercentchild(struct layout *layout, unsigned int node)
{

    unsigned int child;

    for (child = getnode(layout, node)->first; child; child = getnode(layout, child)->next)
    {

        if (getnode(layout, child)->type == HTML_NODE_ELEMENT && (isrelative(&getstyle(layout, child)->height) || isrelative(&getstyle(layout, child)->minheight) || isrelative(&getstyle(layout, child)->maxheight)))
            return 1;

    }

    return 0;

}

static unsigned int usesheight(struct layout *layout, unsigned int node)
{

    struct css_style *style = getstyle(layout, node);

    return haspercentchild(layout, node) || (style->flexbox && style->column) || isfield(layout, node);

}

static unsigned int wantsstretch(struct layout *layout, struct css_style *container, struct layout_flexitem *item, int cross)
{

    if (!isstretched(layout, container, item))
        return 0;

    return haspercentchild(layout, item->node) || (item->mt + item->height + item->mb != cross && usesheight(layout, item->node));

}

static unsigned int needsrestretch(struct layout *layout, struct css_style *container, unsigned int start, unsigned int end, int cross)
{

    unsigned int i;

    for (i = start; i < end; i++)
    {

        if (wantsstretch(layout, container, &layout->flexitems[i], cross))
            return 1;

    }

    return 0;

}

struct gridplace
{

    int from;
    unsigned int span;

};

struct spread
{

    int lead;
    int between;

};

static struct spread spreadcontent(unsigned int align, int extra, unsigned int count)
{

    struct spread spread;

    spread.lead = 0;
    spread.between = 0;

    if (extra <= 0 || !count)
        return spread;

    switch (align)
    {

    case CSS_FLEX_CENTER:
        spread.lead = half(extra);

        break;

    case CSS_FLEX_END:
        spread.lead = extra;

        break;

    case CSS_FLEX_BETWEEN:
        spread.between = (count > 1) ? extra / (int)(count - 1) : 0;

        break;

    case CSS_FLEX_AROUND:
        spread.between = extra / (int)count;
        spread.lead = spread.between / 2;

        break;

    case CSS_FLEX_EVENLY:
        spread.between = extra / (int)(count + 1);
        spread.lead = spread.between;

        break;

    }

    return spread;

}

static struct css_track autotrack(void)
{

    struct css_track track;

    track.minkind = CSS_TRACK_AUTO;
    track.maxkind = CSS_TRACK_AUTO;
    track.minvalue = 0;
    track.maxvalue = 0;

    return track;

}

static struct css_track columntrack(struct css_grid *grid, unsigned int index)
{

    if (grid && grid->repeat)
        return grid->columns[0];

    if (!grid)
        return autotrack();

    return (index < grid->columncount) ? grid->columns[index] : grid->autocolumn;

}

static struct css_track rowtrack(struct css_grid *grid, unsigned int index)
{

    if (!grid)
        return autotrack();

    return (index < grid->rowcount) ? grid->rows[index] : grid->autorow;

}

static int fixedsize(unsigned int kind, int value, int base)
{

    return (kind == CSS_TRACK_PX) ? value : (kind == CSS_TRACK_PERCENT) ? percentof(base, value) : 0;

}

static unsigned int countcolumns(struct css_grid *grid, int width, int gap, unsigned int items)
{

    unsigned int count;

    if (!grid)
        return 1;

    if (grid->repeat)
    {

        int size = max(fixedsize(grid->columns[0].minkind, grid->columns[0].minvalue, width), fixedsize(grid->columns[0].maxkind, grid->columns[0].maxvalue, width));

        count = (size + gap > 0) ? (unsigned int)max((width + gap) / (size + gap), 1) : LAYOUT_GRIDCOLUMNS;

        if (grid->repeat == CSS_REPEAT_FIT && items && items < count)
            count = items;

    }

    else
    {

        count = (grid->columncount > grid->areacolumns) ? grid->columncount : grid->areacolumns;

    }

    return (count < 1) ? 1 : (count > LAYOUT_GRIDCOLUMNS) ? LAYOUT_GRIDCOLUMNS : count;

}

static int lineindex(struct css_gridline *line, unsigned int count)
{

    if (line->span || !line->value)
        return -1;

    return (line->value > 0) ? line->value - 1 : (int)count + 1 + line->value;

}

static struct gridplace placeaxis(struct css_gridline *start, struct css_gridline *end, unsigned int count)
{

    struct gridplace place;
    int from = lineindex(start, count);
    int to = lineindex(end, count);

    place.from = -1;
    place.span = 1;

    if (from >= 0 && to >= 0)
    {

        place.from = min(from, to);
        place.span = (from == to) ? 1 : (unsigned int)((from > to) ? from - to : to - from);

    }

    else if (from >= 0)
    {

        place.from = from;
        place.span = (end->span) ? end->span : 1;

    }

    else if (to >= 0)
    {

        place.span = (start->span) ? start->span : 1;
        place.from = max(to - (int)place.span, 0);

    }

    else
    {

        place.span = max(max(start->span, end->span), 1);

    }

    return place;

}

static unsigned int findarea(struct css_grid *grid, struct layout_flexitem *item, unsigned int name)
{

    unsigned int top = LAYOUT_GRIDROWS;
    unsigned int left = LAYOUT_GRIDCOLUMNS;
    unsigned int bottom = 0;
    unsigned int right = 0;
    unsigned int r;
    unsigned int c;

    for (r = 0; grid && r < grid->arearows; r++)
    {

        for (c = 0; c < grid->areacolumns; c++)
        {

            if (grid->areas[r][c] != name)
                continue;

            top = min(top, r);
            left = min(left, c);
            bottom = max(bottom, r + 1);
            right = max(right, c + 1);

        }

    }

    if (bottom <= top)
        return 0;

    item->row = top;
    item->column = left;
    item->rows = bottom - top;
    item->columns = right - left;

    return 1;

}

static unsigned int isfree(unsigned int cells[LAYOUT_GRIDROWS], unsigned int row, unsigned int column, unsigned int rows, unsigned int columns, unsigned int count)
{

    unsigned int mask = ((columns >= 32) ? 0xFFFFFFFF : ((1u << columns) - 1)) << column;
    unsigned int r;

    if (column + columns > count || row + rows > LAYOUT_GRIDROWS)
        return 0;

    for (r = row; r < row + rows; r++)
    {

        if (cells[r] & mask)
            return 0;

    }

    return 1;

}

static void occupy(unsigned int cells[LAYOUT_GRIDROWS], struct layout_flexitem *item)
{

    unsigned int mask = ((item->columns >= 32) ? 0xFFFFFFFF : ((1u << item->columns) - 1)) << item->column;
    unsigned int r;

    for (r = item->row; r < item->row + item->rows && r < LAYOUT_GRIDROWS; r++)
        cells[r] |= mask;

}

static void placegriditems(struct layout *layout, struct css_grid *grid, unsigned int base, unsigned int count)
{

    unsigned int flow = (grid) ? grid->flow : 0;
    unsigned int rowlimit = (grid) ? max(max(grid->rowcount, grid->arearows), 1) : 1;
    unsigned int cells[LAYOUT_GRIDROWS];
    unsigned int cursorrow = 0;
    unsigned int cursorcolumn = 0;
    unsigned int pass;
    unsigned int i;

    for (i = 0; i < LAYOUT_GRIDROWS; i++)
        cells[i] = 0;

    for (pass = 0; pass < 2; pass++)
    {

        for (i = base; i < layout->flexcount; i++)
        {

            struct layout_flexitem *item = &layout->flexitems[i];
            struct css_style *style = getstyle(layout, item->node);
            struct gridplace rows = placeaxis(&style->gridlines[CSS_GRIDROWSTART], &style->gridlines[CSS_GRIDROWEND], LAYOUT_GRIDROWS);
            struct gridplace columns = placeaxis(&style->gridlines[CSS_GRIDCOLUMNSTART], &style->gridlines[CSS_GRIDCOLUMNEND], count);
            unsigned int named = style->gridarea && findarea(grid, item, style->gridarea);

            if (!named)
            {

                item->rows = min(rows.span, LAYOUT_GRIDROWS);
                item->columns = min(columns.span, count);
                item->row = (rows.from >= 0) ? (unsigned int)rows.from : 0;
                item->column = (columns.from >= 0) ? min((unsigned int)columns.from, count - item->columns) : 0;

            }

            if (pass == 0)
            {

                if (named || (rows.from >= 0 && columns.from >= 0))
                    occupy(cells, item);

                continue;

            }

            if (named || (rows.from >= 0 && columns.from >= 0))
                continue;

            if (flow & CSS_GRIDFLOW_DENSE)
            {

                cursorrow = 0;
                cursorcolumn = 0;

            }

            if (columns.from >= 0)
            {

                if (!(flow & CSS_GRIDFLOW_COLUMN))
                    item->row = cursorrow + ((unsigned int)columns.from < cursorcolumn);

                while (item->row < LAYOUT_GRIDROWS - 1 && !isfree(cells, item->row, item->column, item->rows, item->columns, count))
                    item->row++;

                if (!(flow & CSS_GRIDFLOW_COLUMN))
                {

                    cursorrow = item->row;
                    cursorcolumn = item->column + item->columns;

                }

            }

            else if (rows.from >= 0)
            {

                while (item->column + item->columns < count && !isfree(cells, item->row, item->column, item->rows, item->columns, count))
                    item->column++;

            }

            else if (flow & CSS_GRIDFLOW_COLUMN)
            {

                while (cursorcolumn < count - 1 && (cursorrow + item->rows > max(rowlimit, item->rows) || !isfree(cells, cursorrow, cursorcolumn, item->rows, item->columns, count)))
                {

                    cursorrow++;

                    if (cursorrow + item->rows > rowlimit)
                    {

                        cursorrow = 0;
                        cursorcolumn++;

                    }

                }

                item->row = cursorrow;
                item->column = cursorcolumn;
                cursorrow += item->rows;

            }

            else
            {

                while (cursorrow < LAYOUT_GRIDROWS - 1 && !isfree(cells, cursorrow, cursorcolumn, item->rows, item->columns, count))
                {

                    cursorcolumn++;

                    if (cursorcolumn + item->columns > count)
                    {

                        cursorcolumn = 0;
                        cursorrow++;

                    }

                }

                item->row = cursorrow;
                item->column = cursorcolumn;
                cursorcolumn += item->columns;

            }

            occupy(cells, item);

        }

    }

}

static void sizegridcolumns(struct layout *layout, struct css_grid *grid, unsigned int base, unsigned int count, int width, int gap, unsigned int justify, struct layout_grid *state)
{

    int avail = width - gap * ((int)count - 1);
    int used = 0;
    int fractions = 0;
    int stretch = 0;
    unsigned int c;
    unsigned int i;

    for (c = 0; c < count; c++)
    {

        struct css_track track = columntrack(grid, c);
        int smallest = 0;
        int largest = 0;

        if (track.minkind >= CSS_TRACK_FR || track.minkind == CSS_TRACK_AUTO || track.maxkind >= CSS_TRACK_FR || track.maxkind == CSS_TRACK_AUTO)
        {

            for (i = base; i < layout->flexcount; i++)
            {

                struct layout_flexitem *item = &layout->flexitems[i];

                if (item->column != c || item->columns != 1)
                    continue;

                smallest = max(smallest, measuremin(layout, item->node) + item->ml + item->mr);

                if (track.maxkind == CSS_TRACK_AUTO || track.maxkind == CSS_TRACK_MAXCONTENT || (track.maxkind == CSS_TRACK_FR && layout->measuring))
                    largest = max(largest, measure(layout, item->node, max(avail, 0)) + item->ml + item->mr);

            }

        }

        state->base[c] = (track.minkind == CSS_TRACK_PX || track.minkind == CSS_TRACK_PERCENT) ? fixedsize(track.minkind, track.minvalue, width) : (track.minkind == CSS_TRACK_MAXCONTENT) ? largest : smallest;
        if (track.maxkind == CSS_TRACK_FR && layout->measuring)
            state->base[c] = max(state->base[c], (layout->minimum) ? smallest : largest);

        state->fraction[c] = (track.maxkind == CSS_TRACK_FR) ? track.maxvalue : 0;
        state->limit[c] = (track.maxkind == CSS_TRACK_PX || track.maxkind == CSS_TRACK_PERCENT) ? fixedsize(track.maxkind, track.maxvalue, width) : (track.maxkind == CSS_TRACK_MINCONTENT) ? smallest : (track.maxkind == CSS_TRACK_FR) ? state->base[c] : max(largest, smallest);
        state->limit[c] = max(state->limit[c], state->base[c]);
        used += state->base[c];
        fractions += state->fraction[c];
        stretch += (track.maxkind == CSS_TRACK_AUTO);

    }

    for (c = 0; c < count; c++)
    {

        int room = state->limit[c] - state->base[c];
        int grow = (state->fraction[c]) ? 0 : min(room, max(avail - used, 0));

        state->sizes[c] = state->base[c] + grow;
        used += grow;

    }

    if (layout->measuring)
        return;

    if (fractions && avail > used)
    {

        int leftover = avail;

        for (c = 0; c < count; c++)
            leftover -= (state->fraction[c]) ? 0 : state->sizes[c];

        for (c = 0; c < count; c++)
        {

            if (state->fraction[c])
                state->sizes[c] = max(state->base[c], leftover * state->fraction[c] / fractions);

        }

    }

    else if (stretch && avail > used && justify == CSS_FLEX_START)
    {

        int extra = (avail - used) / stretch;

        for (c = 0; c < count; c++)
        {

            if (columntrack(grid, c).maxkind == CSS_TRACK_AUTO)
                state->sizes[c] += extra;

        }

    }

}

static int gridspan(struct layout_grid *state, struct layout_flexitem *item, unsigned int rows, int rowgap)
{

    return state->tops[min(item->row + item->rows, rows)] - state->tops[item->row] - rowgap;

}

static unsigned int needsgridrestretch(struct layout *layout, struct css_style *container, unsigned int base, struct layout_grid *state, unsigned int rows, int rowgap)
{

    unsigned int i;

    for (i = base; i < layout->flexcount; i++)
    {

        if (wantsstretch(layout, container, &layout->flexitems[i], gridspan(state, &layout->flexitems[i], rows, rowgap)))
            return 1;

    }

    return 0;

}

static int gridedge(struct css_gridline *line, struct css_gridline *other, unsigned int count, int *positions, int origin, int gap, unsigned int end)
{

    int index = lineindex(line, count);
    int otherindex = lineindex(other, count);

    if (index < 0 && line->span && otherindex >= 0)
        index = (end) ? otherindex + (int)line->span : otherindex - (int)line->span;

    if (index < 0 || index > (int)count)
        return LAYOUT_AUTOEDGE;

    return origin + positions[index] - ((end && index > 0) ? gap : 0);

}

static void recordgridareas(struct layout *layout, unsigned int node, struct layout_grid *state, unsigned int count, unsigned int rows, int left, int columngap, int rowgap)
{

    unsigned int i;

    for (i = 0; i < layout->absolutecount; i++)
    {

        struct layout_absolute *absolute = &layout->absolutes[i];
        struct css_style *style = getstyle(layout, absolute->node);

        if (absolute->parent != node)
            continue;

        absolute->arealeft = gridedge(&style->gridlines[CSS_GRIDCOLUMNSTART], &style->gridlines[CSS_GRIDCOLUMNEND], count, state->offsets, left, columngap, 0);
        absolute->arearight = gridedge(&style->gridlines[CSS_GRIDCOLUMNEND], &style->gridlines[CSS_GRIDCOLUMNSTART], count, state->offsets, left, columngap, 1);
        absolute->areatop = (rows) ? gridedge(&style->gridlines[CSS_GRIDROWSTART], &style->gridlines[CSS_GRIDROWEND], rows, state->tops, 0, rowgap, 0) : LAYOUT_AUTOEDGE;
        absolute->areabottom = (rows) ? gridedge(&style->gridlines[CSS_GRIDROWEND], &style->gridlines[CSS_GRIDROWSTART], rows, state->tops, 0, rowgap, 1) : LAYOUT_AUTOEDGE;
        absolute->gridded = absolute->arealeft != LAYOUT_AUTOEDGE || absolute->arearight != LAYOUT_AUTOEDGE || absolute->areatop != LAYOUT_AUTOEDGE || absolute->areabottom != LAYOUT_AUTOEDGE;

    }

}

static void layoutgrid(struct layout *layout, struct flow *flow, unsigned int node)
{

    struct css_style *style = getstyle(layout, node);
    struct css_grid *grid = (style->grid) ? &layout->grids[style->grid - 1] : 0;
    int width = flow->right - flow->left;
    int columngap = getcolumngap(style, width);
    int rowgap = getrowgap(style, layout->boxes[node].definite - 1);
    int fixed = layout->boxes[node].definite - 1;
    unsigned int base = layout->flexcount;
    unsigned int ordered = isordered(layout, node);
    struct layout_grid state;
    unsigned int count;
    unsigned int rows = 0;
    unsigned int child;
    unsigned int i;
    unsigned int r;
    int fractions = 0;
    int autos = 0;
    int room = (fixed >= 0) ? fixed : flexminimum(layout, node, width);
    int y = flow->y;
    unsigned int fragmentcount = layout->fragmentcount;
    unsigned int textcount = layout->textcount;
    unsigned int absolutecount = layout->absolutecount;
    struct spread spread;

    if (layout->griddepth >= LAYOUT_GRIDDEPTH)
    {

        layout->full = 1;

        return;

    }

    layout->griddepth++;

    for (child = nextitem(layout, node, 0, ordered); child; child = nextitem(layout, node, child, ordered))
    {

        struct css_style *childstyle = getstyle(layout, child);
        struct layout_flexitem *item;

        if (layout->flexcount >= LAYOUT_FLEXITEMS)
        {

            layout->full = 1;

            break;

        }

        item = &layout->flexitems[layout->flexcount++];
        item->node = child;
        item->ml = resolve(&childstyle->margin[CSS_LEFT], width);
        item->mr = resolve(&childstyle->margin[CSS_RIGHT], width);
        item->mt = resolve(&childstyle->margin[CSS_TOP], width);
        item->mb = resolve(&childstyle->margin[CSS_BOTTOM], width);

    }

    count = countcolumns(grid, width, columngap, layout->flexcount - base);

    if (grid && (grid->flow & CSS_GRIDFLOW_COLUMN))
    {

        placegriditems(layout, grid, base, LAYOUT_GRIDCOLUMNS);

        for (i = base; i < layout->flexcount; i++)
            count = max(count, layout->flexitems[i].column + layout->flexitems[i].columns);

    }

    else
    {

        placegriditems(layout, grid, base, count);

    }

    sizegridcolumns(layout, grid, base, count, width, columngap, style->justify, &state);

    state.offsets[0] = 0;

    for (i = 0; i < count; i++)
        state.offsets[i + 1] = state.offsets[i] + state.sizes[i] + columngap;

    spread = spreadcontent((layout->measuring) ? CSS_FLEX_START : style->justify, width - (state.offsets[count] - columngap), count);

    for (i = 0; i <= count; i++)
        state.offsets[i] += spread.lead + (int)i * spread.between;

    columngap += spread.between;

    for (i = base; i < layout->flexcount; i++)
        rows = max(rows, layout->flexitems[i].row + layout->flexitems[i].rows);

    rows = max(rows, (grid) ? max(grid->rowcount, grid->arearows) : 0);
    rows = min(rows, LAYOUT_GRIDROWS);

    for (r = 0; r < rows; r++)
    {

        struct css_track track = rowtrack(grid, r);
        int height = fixedsize(track.minkind, track.minvalue, (fixed >= 0) ? fixed : 0);

        state.tops[r] = y;

        for (i = base; i < layout->flexcount; i++)
        {

            struct layout_flexitem *item = &layout->flexitems[i];
            struct css_style *itemstyle = getstyle(layout, item->node);
            int span = state.offsets[item->column + item->columns] - state.offsets[item->column] - columngap;
            unsigned int justify = (itemstyle->justifyself == CSS_FLEX_AUTO) ? style->justifyitems : itemstyle->justifyself;
            unsigned int autoleft = itemstyle->margin[CSS_LEFT].unit == CSS_UNIT_AUTO;
            unsigned int autoright = itemstyle->margin[CSS_RIGHT].unit == CSS_UNIT_AUTO;
            int inside = max(span - item->ml - item->mr, 0);
            int shift = 0;

            if (item->row != r)
                continue;

            if (autoleft || autoright)
                justify = (autoleft && autoright) ? CSS_FLEX_CENTER : (autoleft) ? CSS_FLEX_END : CSS_FLEX_START;

            if (itemstyle->width.unit == CSS_UNIT_PX || itemstyle->width.unit == CSS_UNIT_PERCENT)
                item->size = min(basesize(layout, item->node, span, 0), inside);
            else if (justify != CSS_FLEX_AUTO && justify != CSS_FLEX_STRETCH)
                item->size = min(basesize(layout, item->node, span, 0), max(inside, measuremin(layout, item->node)));
            else
                item->size = inside;

            if (justify == CSS_FLEX_CENTER)
                shift = half(inside - item->size);
            else if (justify == CSS_FLEX_END)
                shift = inside - item->size;

            placeflexitem(layout, item, flow->left + state.offsets[item->column] + shift, y);

        }

        for (i = base; i < layout->flexcount; i++)
        {

            struct layout_flexitem *item = &layout->flexitems[i];

            if (item->row + item->rows - 1 == r)
                height = max(height, item->mt + item->height + item->mb - (y - state.tops[item->row]));

        }

        if (track.maxkind == CSS_TRACK_PX || track.maxkind == CSS_TRACK_PERCENT)
            height = fixedsize(track.maxkind, track.maxvalue, (fixed >= 0) ? fixed : 0);

        fractions += (track.maxkind == CSS_TRACK_FR) ? track.maxvalue : 0;
        autos += (track.maxkind == CSS_TRACK_AUTO);
        state.heights[r] = height;
        y += height + rowgap;

    }

    state.tops[rows] = y;

    if (rows && room > y - flow->y - rowgap && !layout->measuring)
    {

        int extra = room - (y - flow->y - rowgap);
        unsigned int stretching = (fixed >= 0 && fractions) || ((style->aligncontent == CSS_FLEX_AUTO || style->aligncontent == CSS_FLEX_STRETCH) && autos);
        int shift = 0;

        spread = spreadcontent((stretching) ? CSS_FLEX_START : style->aligncontent, extra, rows);

        for (r = 0; r < rows; r++)
        {

            struct css_track track = rowtrack(grid, r);
            int grow = 0;

            if (stretching && fixed >= 0 && fractions)
                grow = (track.maxkind == CSS_TRACK_FR) ? extra * track.maxvalue / fractions : 0;
            else if (stretching)
                grow = (track.maxkind == CSS_TRACK_AUTO) ? extra / autos : 0;

            state.tops[r] += shift + spread.lead + (int)r * spread.between;
            state.heights[r] += grow;
            shift += grow;

        }

        state.tops[rows] = state.tops[rows - 1] + state.heights[rows - 1] + rowgap;

        for (i = base; i < layout->flexcount; i++)
        {

            struct layout_flexitem *item = &layout->flexitems[i];
            int moved = state.tops[item->row] - layout->boxes[item->node].y + item->mt;

            if (moved)
                translate(layout, item->node, item->fragmentstart, item->fragmentend, 0, moved, 1);

        }

    }

    if (!layout->measuring && needsgridrestretch(layout, style, base, &state, rows, rowgap))
    {

        layout->fragmentcount = fragmentcount;
        layout->textcount = textcount;
        layout->absolutecount = absolutecount;

        for (i = base; i < layout->flexcount; i++)
        {

            struct layout_flexitem *item = &layout->flexitems[i];

            if (isstretched(layout, style, item))
            {

                layout->heightnode = item->node;
                layout->forceheight = gridspan(&state, item, rows, rowgap) - item->mt - item->mb;

            }

            placeflexitem(layout, item, layout->boxes[item->node].x - item->ml, state.tops[item->row]);

            layout->heightnode = 0;

        }

    }

    for (i = base; i < layout->flexcount; i++)
    {

        struct layout_flexitem *item = &layout->flexitems[i];

        alignflexitem(layout, item, getalign(style, getstyle(layout, item->node)), gridspan(&state, item, rows, rowgap) - item->mt - item->height - item->mb, 0);

    }

    if (!layout->measuring)
        recordgridareas(layout, node, &state, count, rows, flow->left, columngap, rowgap);

    layout->flexcount = base;
    layout->griddepth--;
    flow->y = (rows) ? state.tops[rows] - rowgap : y;

}

static int stretchedbase(struct layout *layout, struct css_style *container, struct layout_flexitem *item, int cross)
{

    struct css_style *style = getstyle(layout, item->node);
    struct layout_picture *picture = (layout->picture[item->node]) ? &layout->pictures[layout->picture[item->node] - 1] : 0;
    int ratiowidth = 0;
    int ratioheight = 0;
    int vertical = style->borderwidth[CSS_TOP] + style->borderwidth[CSS_BOTTOM] + resolve(&style->padding[CSS_TOP], 0) + resolve(&style->padding[CSS_BOTTOM], 0);
    int horizontal = style->borderwidth[CSS_LEFT] + style->borderwidth[CSS_RIGHT] + resolve(&style->padding[CSS_LEFT], 0) + resolve(&style->padding[CSS_RIGHT], 0);
    int height;

    if (style->width.unit != CSS_UNIT_AUTO || style->height.unit != CSS_UNIT_AUTO || style->basis.unit != CSS_UNIT_AUTO || getalign(container, style) != CSS_FLEX_STRETCH)
        return -1;

    if (style->margin[CSS_TOP].unit == CSS_UNIT_AUTO || style->margin[CSS_BOTTOM].unit == CSS_UNIT_AUTO)
        return -1;

    if (picture && isreplaced(layout, item->node))
    {

        ratiowidth = (int)picture->ratiowidth;
        ratioheight = (int)picture->ratioheight;

    }

    else if (isembedded(getnode(layout, item->node)->tag) && getnode(layout, item->node)->tag != HTML_TAG_IFRAME)
    {

        ratiowidth = (int)attributesize(layout, item->node, "width", 300);
        ratioheight = (int)attributesize(layout, item->node, "height", 150);

    }

    else if (style->aspect && !isreplaced(layout, item->node))
    {

        ratiowidth = (int)style->aspect;
        ratioheight = 1000;

    }

    if (!ratiowidth || !ratioheight)
        return -1;

    height = cross - item->mt - item->mb;

    if (style->aspect && !isreplaced(layout, item->node) && style->borderbox)
        return max(height * ratiowidth / ratioheight, 0);

    return max(height - vertical, 0) * ratiowidth / ratioheight + horizontal;

}

static int itembaseline(struct layout *layout, struct layout_flexitem *item, int y)
{

    unsigned int found = 0;
    int top = 0;
    int baseline = 0;
    unsigned int i;

    for (i = item->fragmentstart; i < item->fragmentend; i++)
    {

        struct layout_fragment *fragment = &layout->fragments[i];

        if (fragment->type == LAYOUT_FRAGMENT_TEXT && (!found || fragment->y < top))
        {

            found = 1;
            top = fragment->y;
            baseline = fragment->y + fragment->ascent;

        }

    }

    return (found) ? baseline - y : item->mt + item->height;

}

static void layoutflexrow(struct layout *layout, struct flow *flow, unsigned int node)
{

    struct css_style *style = getstyle(layout, node);
    int availw = flow->right - flow->left;
    int gap = getcolumngap(style, availw);
    unsigned int justify = (style->reverse && !style->justifyphysical && style->justify == CSS_FLEX_START) ? CSS_FLEX_END : (style->reverse && !style->justifyphysical && style->justify == CSS_FLEX_END) ? CSS_FLEX_START : style->justify;
    int fixed = layout->boxes[node].definite - 1;
    int minimum = flexminimum(layout, node, availw);
    unsigned int base = layout->flexcount;
    unsigned int ordered = isordered(layout, node);
    unsigned int lines[FLEXLINES];
    unsigned int linecount = 0;
    unsigned int stretchlines = style->aligncontent == CSS_FLEX_AUTO || style->aligncontent == CSS_FLEX_STRETCH;
    int room = (fixed >= 0) ? fixed : minimum;
    unsigned int start;
    unsigned int child;
    int y = flow->y;

    for (child = nextitem(layout, node, 0, ordered); child; child = nextitem(layout, node, child, ordered))
    {

        struct css_style *childstyle;
        struct layout_flexitem *item;

        if (layout->flexcount >= LAYOUT_FLEXITEMS)
        {

            layout->full = 1;

            break;

        }

        childstyle = getstyle(layout, child);
        item = &layout->flexitems[layout->flexcount++];
        item->node = child;
        item->ml = resolve(&childstyle->margin[CSS_LEFT], availw);
        item->mr = resolve(&childstyle->margin[CSS_RIGHT], availw);
        item->mt = resolve(&childstyle->margin[CSS_TOP], availw);
        item->mb = resolve(&childstyle->margin[CSS_BOTTOM], availw);
        item->automargins = (childstyle->margin[CSS_LEFT].unit == CSS_UNIT_AUTO) + (childstyle->margin[CSS_RIGHT].unit == CSS_UNIT_AUTO) * 2;
        item->size = basesize(layout, child, availw, !layout->measuring);

        if (fixed >= 0 && !style->wrap)
        {

            int stretched = stretchedbase(layout, style, item, fixed);

            if (stretched >= 0)
                item->size = stretched;

        }

    }

    for (start = base; start < layout->flexcount;)
    {

        unsigned int end;
        unsigned int autos = 0;
        unsigned int count;
        unsigned int i;
        int used = 0;
        int free;
        int offset = 0;
        int spacing = 0;
        unsigned int fragmentcount;
        unsigned int textcount;
        unsigned int absolutecount;
        int cross = 0;
        int above = 0;
        int below = 0;
        unsigned int baselines = 0;
        int x;

        for (end = start; end < layout->flexcount; end++)
        {

            struct layout_flexitem *item = &layout->flexitems[end];
            int outer = item->ml + item->size + item->mr + ((end > start) ? gap : 0);

            if (style->wrap && end > start && used + outer > availw + (int)(end - start + 2) / 2)
                break;

            used += outer;

        }

        count = end - start;
        free = availw - used;

        if (!layout->measuring && free)
        {

            flexsizes(layout, start, end, free, availw);

            for (used = 0, i = start; i < end; i++)
                used += layout->flexitems[i].ml + layout->flexitems[i].size + layout->flexitems[i].mr + ((i > start) ? gap : 0);

            free = availw - used;

        }

        for (i = start; i < end; i++)
            autos += (layout->flexitems[i].automargins & 1) + (layout->flexitems[i].automargins >> 1);

        if (!layout->measuring && free > 0 && autos)
        {

            for (i = start; i < end; i++)
            {

                struct layout_flexitem *item = &layout->flexitems[i];

                if (item->automargins & 1)
                    item->ml += free / (int)autos;

                if (item->automargins & 2)
                    item->mr += free / (int)autos;

            }

            free = 0;

        }

        if (!layout->measuring)
        {

            struct spread spread = spreadcontent(justify, free, count);

            offset = spread.lead;
            spacing = spread.between;

        }

        x = flow->left + offset;
        fragmentcount = layout->fragmentcount;
        textcount = layout->textcount;
        absolutecount = layout->absolutecount;

        for (i = start; i < end; i++)
        {

            struct layout_flexitem *item = &layout->flexitems[i];

            if (i > start)
                x += gap + spacing;

            x += placeflexitem(layout, item, x, y);
            cross = max(cross, item->mt + item->height + item->mb);

        }

        for (i = start; i < end; i++)
        {

            struct layout_flexitem *item = &layout->flexitems[i];

            if (getalign(style, getstyle(layout, item->node)) == CSS_FLEX_BASELINE)
            {

                int baseline = itembaseline(layout, item, y);

                above = (baselines) ? max(above, baseline) : baseline;
                below = (baselines) ? max(below, item->mt + item->height + item->mb - baseline) : item->mt + item->height + item->mb - baseline;
                baselines++;

            }

        }

        if (baselines)
            cross = max(cross, above + below);

        if (start == base && end == layout->flexcount && (!style->wrap || stretchlines))
            cross = max((fixed >= 0) ? fixed : cross, minimum);

        if (start == base && end == layout->flexcount && !style->wrap && fixed < 0 && resolveheight(layout, node, &style->maxheight, availw) >= 0)
            cross = max(min(cross, resolveheight(layout, node, &style->maxheight, availw)), minimum);

        if (!layout->measuring && needsrestretch(layout, style, start, end, cross))
        {

            layout->fragmentcount = fragmentcount;
            layout->textcount = textcount;
            layout->absolutecount = absolutecount;

            for (i = start; i < end; i++)
            {

                struct layout_flexitem *item = &layout->flexitems[i];
                int left = layout->boxes[item->node].x - item->ml;

                if (isstretched(layout, style, item))
                {

                    layout->heightnode = item->node;
                    layout->forceheight = cross - item->mt - item->mb;

                }

                placeflexitem(layout, item, left, y);

                layout->heightnode = 0;

            }

        }

        for (i = start; i < end; i++)
        {

            struct layout_flexitem *item = &layout->flexitems[i];
            unsigned int align = getalign(style, getstyle(layout, item->node));
            int shift = (align == CSS_FLEX_BASELINE) ? above - itembaseline(layout, item, y) : 0;

            if (shift)
                translate(layout, item->node, item->fragmentstart, item->fragmentend, 0, shift, 1);
            else if (align != CSS_FLEX_BASELINE)
                alignflexitem(layout, item, align, cross - item->mt - item->height - item->mb, 0);

        }

        y += cross;

        if (linecount < FLEXLINES)
            lines[linecount++] = start;

        start = end;

        if (start < layout->flexcount)
            y += getrowgap(style, layout->boxes[node].definite - 1);

    }

    if (!layout->measuring && linecount && (linecount > 1 || style->wrap) && room > y - flow->y)
    {

        int extra = (room - (y - flow->y)) / (int)linecount;
        struct spread spread = spreadcontent((stretchlines) ? CSS_FLEX_START : style->aligncontent, room - (y - flow->y), linecount);
        unsigned int line;

        for (line = 0; line < linecount; line++)
        {

            unsigned int last = (line + 1 < linecount) ? lines[line + 1] : layout->flexcount;
            int moved = (stretchlines) ? extra * (int)line : spread.lead + spread.between * (int)line;
            unsigned int i;

            for (i = lines[line]; i < last; i++)
            {

                struct layout_flexitem *item = &layout->flexitems[i];

                if (moved)
                    translate(layout, item->node, item->fragmentstart, item->fragmentend, 0, moved, 1);

                if (stretchlines)
                    alignflexitem(layout, item, getalign(style, getstyle(layout, item->node)), extra, 0);

            }

        }

        y = flow->y + room;

    }

    layout->flexcount = base;
    flow->y = y;
    flow->pending = 0;

}

static unsigned int countautomargins(struct css_style *style, unsigned int first, unsigned int second)
{

    return (style->margin[first].unit == CSS_UNIT_AUTO) + (style->margin[second].unit == CSS_UNIT_AUTO);

}

static unsigned int columnalign(struct css_style *container, struct css_style *style)
{

    if (style->margin[CSS_LEFT].unit == CSS_UNIT_AUTO)
        return (style->margin[CSS_RIGHT].unit == CSS_UNIT_AUTO) ? CSS_FLEX_CENTER : CSS_FLEX_END;

    if (style->margin[CSS_RIGHT].unit == CSS_UNIT_AUTO)
        return CSS_FLEX_START;

    return getalign(container, style);

}

static int contentheight(struct layout *layout, unsigned int node);

static int childheight(struct layout *layout, unsigned int child)
{

    struct css_style *style = getstyle(layout, child);
    int height = layout->boxes[child].h;

    if (style->height.unit == CSS_UNIT_PERCENT && !isreplaced(layout, child))
    {

        int edges = (style->borderbox) ? 0 : style->borderwidth[CSS_TOP] + style->borderwidth[CSS_BOTTOM] + resolve(&style->padding[CSS_TOP], 0) + resolve(&style->padding[CSS_BOTTOM], 0);

        height = contentheight(layout, child);

        if (style->minheight.unit == CSS_UNIT_PX)
            height = max(height, style->minheight.value + edges);

    }

    return height;

}

static int contentheight(struct layout *layout, unsigned int node)
{

    struct css_style *style = getstyle(layout, node);
    struct layout_box *box = &layout->boxes[node];
    int top = box->y + style->borderwidth[CSS_TOP] + resolve(&style->padding[CSS_TOP], 0);
    int bottom = top;
    unsigned int child;
    unsigned int i;

    for (child = getnode(layout, node)->first; child; child = getnode(layout, child)->next)
    {

        struct css_style *childstyle = getstyle(layout, child);

        if (style->flexbox && getnode(layout, child)->type == HTML_NODE_ELEMENT && layout->boxes[child].placed && childstyle->position != CSS_POSITION_ABSOLUTE && childstyle->position != CSS_POSITION_FIXED)
        {

            int outer = resolve(&childstyle->margin[CSS_TOP], 0) + childheight(layout, child) + resolve(&childstyle->margin[CSS_BOTTOM], 0);

            if (style->column)
                bottom += outer + ((bottom > top) ? getrowgap(style, 0) : 0);
            else
                bottom = max(bottom, top + outer);

            continue;

        }

        if (getnode(layout, child)->type == HTML_NODE_TEXT)
        {

            for (i = 0; i < layout->fragmentcount; i++)
            {

                if (layout->fragments[i].node == child)
                    bottom = max(bottom, layout->fragments[i].y + layout->fragments[i].h);

            }

        }

        else if (layout->boxes[child].placed && childstyle->position != CSS_POSITION_ABSOLUTE && childstyle->position != CSS_POSITION_FIXED)
        {

            bottom = max(bottom, layout->boxes[child].y + childheight(layout, child) + resolve(&childstyle->margin[CSS_BOTTOM], 0));

        }

    }

    return bottom - box->y + resolve(&style->padding[CSS_BOTTOM], 0) + style->borderwidth[CSS_BOTTOM];

}

static int columnedges(struct css_style *style)
{

    return (style->borderbox) ? 0 : style->borderwidth[CSS_TOP] + style->borderwidth[CSS_BOTTOM] + resolve(&style->padding[CSS_TOP], 0) + resolve(&style->padding[CSS_BOTTOM], 0);

}

static int replacedminimum(struct layout *layout, struct layout_flexitem *item, struct css_style *style, int edges)
{

    struct layout_picture *picture = (layout->picture[item->node]) ? &layout->pictures[layout->picture[item->node] - 1] : 0;
    int vertical = style->borderwidth[CSS_TOP] + style->borderwidth[CSS_BOTTOM] + resolve(&style->padding[CSS_TOP], 0) + resolve(&style->padding[CSS_BOTTOM], 0);
    int horizontal = style->borderwidth[CSS_LEFT] + style->borderwidth[CSS_RIGHT] + resolve(&style->padding[CSS_LEFT], 0) + resolve(&style->padding[CSS_RIGHT], 0);
    int content = (picture && picture->ratiowidth) ? max(layout->boxes[item->node].w - horizontal, 0) * (int)picture->ratioheight / (int)picture->ratiowidth + vertical : -1;
    char *alt = html_getattribute(layout->document, item->node, "alt");

    if (content < 0 && alt && alt[0])
        return 0;

    if (style->height.unit == CSS_UNIT_PX)
        return (content >= 0) ? min(style->height.value + edges, content) : style->height.value + edges;

    return max(content, 0);

}

static void columnlimits(struct layout *layout, struct layout_flexitem *item, int fixed)
{

    struct css_style *style = getstyle(layout, item->node);
    int edges = columnedges(style);

    if (style->basis.unit == CSS_UNIT_PX || (style->basis.unit == CSS_UNIT_PERCENT && fixed >= 0))
        item->main = resolve(&style->basis, max(fixed, 0)) + edges;
    else
        item->main = item->height;

    if (style->minheight.unit == CSS_UNIT_PX || (style->minheight.unit == CSS_UNIT_PERCENT && fixed >= 0))
        item->minimum = resolve(&style->minheight, max(fixed, 0)) + edges;
    else if (style->minheight.unit == CSS_UNIT_PERCENT || style->overflow)
        item->minimum = 0;
    else if (isreplaced(layout, item->node))
        item->minimum = replacedminimum(layout, item, style, edges);
    else if (style->height.unit == CSS_UNIT_AUTO)
        item->minimum = item->height;
    else
        item->minimum = min(item->height, contentheight(layout, item->node));

    if (style->maxheight.unit == CSS_UNIT_PX || (style->maxheight.unit == CSS_UNIT_PERCENT && fixed >= 0))
        item->maximum = max(resolve(&style->maxheight, max(fixed, 0)) + edges, item->minimum);
    else if (style->maxheight.unit == CSS_UNIT_MINCONTENT || style->maxheight.unit == CSS_UNIT_FIT)
        item->maximum = max(contentheight(layout, item->node), item->minimum);
    else
        item->maximum = 0x7FFFFFFF;

}

static unsigned int needsdefinite(struct layout *layout, unsigned int node)
{

    struct css_style *style = getstyle(layout, node);

    return style->display == CSS_DISPLAY_FLEX || style->gridbox || haspercentchild(layout, node);

}

static int flexcolumnsizes(struct layout *layout, struct flow *flow, unsigned int node, unsigned int base, unsigned int fragmentcount, unsigned int textcount, unsigned int absolutecount, int fixed, int minimum)
{

    struct css_style *style = getstyle(layout, node);
    int availw = flow->right - flow->left;
    int gap = getrowgap(style, fixed);
    int definite = fixed;
    unsigned int relayout = 0;
    int hypothetical = 0;
    int used = 0;
    int offset = 0;
    int y = flow->y;
    unsigned int i;

    for (i = base; i < layout->flexcount; i++)
    {

        struct layout_flexitem *item = &layout->flexitems[i];
        int extra = item->mt + item->mb + ((i > base) ? gap : 0);

        columnlimits(layout, item, fixed);

        hypothetical += min(max(item->main, item->minimum), item->maximum) + extra;
        used += item->main + extra;

    }

    if (definite < 0 && minimum > hypothetical)
        definite = minimum;

    for (i = base; i < layout->flexcount; i++)
    {

        struct layout_flexitem *item = &layout->flexitems[i];
        struct css_style *childstyle = getstyle(layout, item->node);
        int clamped = min(max(item->main, item->minimum), item->maximum);
        unsigned int growing = definite >= 0 && hypothetical < definite;

        item->frozen = definite < 0 || ((growing) ? !childstyle->grow || item->main > clamped : !childstyle->shrink || item->main < clamped);

        if (item->frozen)
        {

            used += clamped - item->main;
            item->main = clamped;

        }

    }

    if (definite >= 0)
        flexdistribute(layout, base, layout->flexcount, definite - used, 1, availw);

    for (i = base; i < layout->flexcount; i++)
    {

        struct layout_flexitem *item = &layout->flexitems[i];

        item->main = min(item->main, max(item->maximum, item->minimum));

        if (item->main < item->height || (item->main != item->height && needsdefinite(layout, item->node)) || (definite >= 0 && getstyle(layout, item->node)->grow && needsdefinite(layout, item->node)))
            relayout = 1;

    }

    if (relayout)
    {

        layout->fragmentcount = fragmentcount;
        layout->textcount = textcount;
        layout->absolutecount = absolutecount;

        for (i = base; i < layout->flexcount; i++)
        {

            struct layout_flexitem *item = &layout->flexitems[i];
            int main = item->main;

            if (i > base)
                y += gap;

            if (main != item->height || (definite >= 0 && needsdefinite(layout, item->node)))
            {

                layout->heightnode = item->node;
                layout->forceheight = main;

            }

            alignflexitem(layout, item, columnalign(style, getstyle(layout, item->node)), availw - placeflexitem(layout, item, flow->left, y), 1);

            layout->heightnode = 0;
            y += item->mt + item->height + item->mb;

        }

        return y;

    }

    for (i = base; i < layout->flexcount; i++)
    {

        struct layout_flexitem *item = &layout->flexitems[i];

        if (i > base)
            y += gap;

        if (offset)
            translate(layout, item->node, item->fragmentstart, item->fragmentend, 0, offset, 1);

        if (item->main > item->height)
        {

            layout->boxes[item->node].h += item->main - item->height;
            offset += item->main - item->height;
            item->height = item->main;

        }

        y += item->mt + item->height + item->mb;

    }

    return y;

}

static void layoutflexcolumn(struct layout *layout, struct flow *flow, unsigned int node)
{

    struct css_style *style = getstyle(layout, node);
    int availw = flow->right - flow->left;
    int gap = getrowgap(style, layout->boxes[node].definite - 1);
    int fixed = layout->boxes[node].definite - 1;
    int minimum = flexminimum(layout, node, availw);
    unsigned int base = layout->flexcount;
    unsigned int ordered = isordered(layout, node);
    unsigned int fragmentcount = layout->fragmentcount;
    unsigned int textcount = layout->textcount;
    unsigned int absolutecount = layout->absolutecount;
    unsigned int child;
    unsigned int i;
    int y = flow->y;

    for (child = nextitem(layout, node, 0, ordered); child; child = nextitem(layout, node, child, ordered))
    {

        struct css_style *childstyle;
        struct layout_flexitem *item;
        unsigned int align;
        int outer;

        if (layout->flexcount >= LAYOUT_FLEXITEMS)
        {

            layout->full = 1;

            break;

        }

        childstyle = getstyle(layout, child);
        align = columnalign(style, childstyle);
        item = &layout->flexitems[layout->flexcount++];
        item->node = child;
        item->ml = resolve(&childstyle->margin[CSS_LEFT], availw);
        item->mr = resolve(&childstyle->margin[CSS_RIGHT], availw);
        item->mt = resolve(&childstyle->margin[CSS_TOP], availw);
        item->mb = resolve(&childstyle->margin[CSS_BOTTOM], availw);
        item->size = (align == CSS_FLEX_STRETCH && !layout->measuring && childstyle->width.unit != CSS_UNIT_PX && childstyle->width.unit != CSS_UNIT_PERCENT && !isreplaced(layout, child)) ? clampsize(childstyle, availw - item->ml - item->mr, availw) : min(basesize(layout, child, availw, 0), max(availw - item->ml - item->mr, 0));

        if (layout->flexcount > base + 1)
            y += gap;

        outer = placeflexitem(layout, item, flow->left, y);

        alignflexitem(layout, item, align, availw - outer, 1);

        y += item->mt + item->height + item->mb;

    }

    if (!layout->measuring && layout->flexcount > base)
        y = flexcolumnsizes(layout, flow, node, base, fragmentcount, textcount, absolutecount, fixed, minimum);

    if (fixed < 0 && minimum > y - flow->y)
        fixed = minimum;

    if (fixed >= 0 && !layout->measuring && layout->flexcount > base)
    {

        int free = fixed - (y - flow->y);
        unsigned int count = layout->flexcount - base;
        unsigned int automargins = 0;
        int offset = 0;
        int spacing = 0;

        for (i = base; i < layout->flexcount; i++)
            automargins += countautomargins(getstyle(layout, layout->flexitems[i].node), CSS_TOP, CSS_BOTTOM);

        if (free > 0 && automargins)
        {

            for (i = base; i < layout->flexcount; i++)
            {

                struct layout_flexitem *item = &layout->flexitems[i];
                struct css_style *childstyle = getstyle(layout, item->node);

                if (childstyle->margin[CSS_TOP].unit == CSS_UNIT_AUTO)
                    offset += free / (int)automargins;

                if (offset)
                    translate(layout, item->node, item->fragmentstart, item->fragmentend, 0, offset, 1);

                if (childstyle->margin[CSS_BOTTOM].unit == CSS_UNIT_AUTO)
                    offset += free / (int)automargins;

            }

        }

        else if (free > 0 || style->justify == CSS_FLEX_CENTER || style->justify == CSS_FLEX_END)
        {

            switch (style->justify)
            {

            case CSS_FLEX_END:
                offset = free;

                break;

            case CSS_FLEX_CENTER:
                offset = half(free);

                break;

            case CSS_FLEX_BETWEEN:
                spacing = (count > 1) ? free / (int)(count - 1) : 0;

                break;

            case CSS_FLEX_AROUND:
                spacing = free / (int)count;
                offset = spacing / 2;

                break;

            case CSS_FLEX_EVENLY:
                spacing = free / (int)(count + 1);
                offset = spacing;

                break;

            }

            for (i = base; i < layout->flexcount; i++)
            {

                struct layout_flexitem *item = &layout->flexitems[i];
                int delta = offset + spacing * (int)(i - base);

                if (delta)
                    translate(layout, item->node, item->fragmentstart, item->fragmentend, 0, delta, 1);

            }

        }

    }

    layout->flexcount = base;
    flow->y = y;
    flow->pending = 0;

}

static unsigned int isroot(struct layout *layout, unsigned int node)
{

    struct css_style *style = getstyle(layout, node);
    unsigned int parent = getnode(layout, node)->parent;
    struct css_style *container = (parent) ? getstyle(layout, parent) : 0;

    if (style->floating || style->overflow || isabsolute(style) || style->flexbox || style->display == CSS_DISPLAY_INLINEBLOCK || style->display == CSS_DISPLAY_TABLE || style->display == CSS_DISPLAY_ROW || style->display == CSS_DISPLAY_CELL || style->gridbox || style->display == CSS_DISPLAY_FLEX)
        return 1;

    return !container || container->flexbox || container->display == CSS_DISPLAY_FLEX || container->gridbox;

}

static unsigned int findcontainer(struct layout *layout, unsigned int node)
{

    unsigned int html = layout->document->html;

    if (getstyle(layout, node)->position == CSS_POSITION_FIXED)
        return html;

    for (node = getnode(layout, node)->parent; node && node != html; node = getnode(layout, node)->parent)
    {

        struct css_style *style = getstyle(layout, node);

        if (style->position != CSS_POSITION_STATIC && style->display != CSS_DISPLAY_INLINE)
            return node;

    }

    return html;

}

static unsigned int isinside(struct layout *layout, unsigned int node, unsigned int ancestor)
{

    while (node && node != ancestor)
        node = getnode(layout, node)->parent;

    return node == ancestor;

}

static unsigned int findinline(struct layout *layout, unsigned int node, unsigned int container)
{

    for (node = getnode(layout, node)->parent; node && node != container; node = getnode(layout, node)->parent)
    {

        struct css_style *style = getstyle(layout, node);

        if (style->position != CSS_POSITION_STATIC && style->display == CSS_DISPLAY_INLINE)
            return node;

    }

    return 0;

}

static struct area getcontaining(struct layout *layout, unsigned int container, struct layout_absolute *absolute)
{

    struct css_style *style = getstyle(layout, container);
    struct layout_box *box = &layout->boxes[container];
    unsigned int owner = findinline(layout, absolute->node, container);
    unsigned int found = 0;
    struct area area;
    int right = 0;
    int bottom = 0;
    unsigned int i;

    area.x = box->x + style->borderwidth[CSS_LEFT];
    area.y = box->y + style->borderwidth[CSS_TOP];
    area.w = box->w - style->borderwidth[CSS_LEFT] - style->borderwidth[CSS_RIGHT];
    area.h = box->h - style->borderwidth[CSS_TOP] - style->borderwidth[CSS_BOTTOM];

    if (container == layout->document->html && style->position == CSS_POSITION_STATIC)
    {

        area.y = 0;
        area.h = layout->viewheight;

    }

    if (absolute->gridded && absolute->parent == container)
    {

        int x0 = (absolute->arealeft != LAYOUT_AUTOEDGE) ? absolute->arealeft : area.x;
        int x1 = (absolute->arearight != LAYOUT_AUTOEDGE) ? absolute->arearight : area.x + area.w;
        int y0 = (absolute->areatop != LAYOUT_AUTOEDGE) ? absolute->areatop : area.y;
        int y1 = (absolute->areabottom != LAYOUT_AUTOEDGE) ? absolute->areabottom : area.y + area.h;

        area.x = x0;
        area.y = y0;
        area.w = max(x1 - x0, 0);
        area.h = max(y1 - y0, 0);

        return area;

    }

    if (!owner)
        return area;

    for (i = 0; i < layout->fragmentcount; i++)
    {

        struct layout_fragment *fragment = &layout->fragments[i];

        if (!isinside(layout, fragment->node, owner))
            continue;

        if (!found || fragment->x < area.x)
            area.x = fragment->x;

        if (!found || fragment->y < area.y)
            area.y = fragment->y;

        if (!found || fragment->x + fragment->w > right)
            right = fragment->x + fragment->w;

        if (!found || fragment->y + fragment->h > bottom)
            bottom = fragment->y + fragment->h;

        found = 1;

    }

    if (!found)
        return area;

    style = getstyle(layout, owner);
    area.x -= resolve(&style->padding[CSS_LEFT], 0);
    area.y -= resolve(&style->padding[CSS_TOP], 0);
    area.w = right + resolve(&style->padding[CSS_RIGHT], 0) - area.x;
    area.h = bottom + resolve(&style->padding[CSS_BOTTOM], 0) - area.y;

    return area;

}

static int staticshift(struct layout *layout, unsigned int node, int top, int outer)
{

    unsigned int parent = getnode(layout, node)->parent;
    struct css_style *style = getstyle(layout, parent);
    struct layout_box *box = &layout->boxes[parent];
    unsigned int align = getalign(style, getstyle(layout, node));
    int inner = box->y + style->borderwidth[CSS_TOP] + resolve(&style->padding[CSS_TOP], box->w);
    int space = box->h - style->borderwidth[CSS_TOP] - style->borderwidth[CSS_BOTTOM] - resolve(&style->padding[CSS_TOP], box->w) - resolve(&style->padding[CSS_BOTTOM], box->w) - outer;

    if (!(style->flexbox || style->display == CSS_DISPLAY_FLEX) || style->column)
        return 0;

    if (align == CSS_FLEX_CENTER)
        return inner + space / 2 - top;

    if (align == CSS_FLEX_END)
        return inner + space - top;

    return 0;

}

static int flexstatic(struct layout *layout, unsigned int parent, unsigned int child, int size, unsigned int vertical)
{

    struct css_style *style = getstyle(layout, parent);
    struct css_style *childstyle = getstyle(layout, child);
    struct layout_box *box = &layout->boxes[parent];
    unsigned int side = (vertical) ? CSS_TOP : CSS_LEFT;
    unsigned int other = (vertical) ? CSS_BOTTOM : CSS_RIGHT;
    int space = ((vertical) ? box->h : box->w) - style->borderwidth[side] - style->borderwidth[other] - resolve(&style->padding[side], box->w) - resolve(&style->padding[other], box->w);
    unsigned int align;

    if ((style->column != 0) == (vertical != 0))
    {

        align = style->justify;

        if (align == CSS_FLEX_AROUND || align == CSS_FLEX_EVENLY)
            align = CSS_FLEX_CENTER;

        if (style->reverse && !style->justifyphysical)
            align = (align == CSS_FLEX_END) ? CSS_FLEX_START : (align == CSS_FLEX_CENTER) ? CSS_FLEX_CENTER : CSS_FLEX_END;

    }

    else
    {

        align = (childstyle->alignself != CSS_FLEX_AUTO) ? childstyle->alignself : style->alignitems;

    }

    if (align == CSS_FLEX_CENTER)
        return half(space - size);

    return (align == CSS_FLEX_END) ? space - size : 0;

}

static void placeabsolute(struct layout *layout, unsigned int container, struct layout_absolute *absolute)
{

    struct area area = getcontaining(layout, container, absolute);
    struct css_style *style = getstyle(layout, absolute->node);
    int cx = area.x;
    int cy = area.y;
    int cw = area.w;
    int ch = area.h;
    unsigned int hasleft = style->inset[CSS_LEFT].unit <= CSS_UNIT_PERCENT;
    unsigned int hasright = style->inset[CSS_RIGHT].unit <= CSS_UNIT_PERCENT;
    unsigned int hastop = style->inset[CSS_TOP].unit <= CSS_UNIT_PERCENT;
    unsigned int hasbottom = style->inset[CSS_BOTTOM].unit <= CSS_UNIT_PERCENT;
    int left = (hasleft) ? resolve(&style->inset[CSS_LEFT], cw) : 0;
    int right = (hasright) ? resolve(&style->inset[CSS_RIGHT], cw) : 0;
    int ml = resolve(&style->margin[CSS_LEFT], cw);
    int mr = resolve(&style->margin[CSS_RIGHT], cw);
    int mt = resolve(&style->margin[CSS_TOP], cw);
    int mb = resolve(&style->margin[CSS_BOTTOM], cw);
    unsigned int fragmentstart = layout->fragmentcount;
    int extent = layout->extent;
    unsigned int haswidth = style->width.unit == CSS_UNIT_PX || style->width.unit == CSS_UNIT_PERCENT;
    unsigned int heightnode;
    int forceheight;
    int width;
    int x;
    int y;
    int height;

    if (style->position == CSS_POSITION_FIXED)
    {

        cy = 0;
        ch = layout->viewheight;

    }

    heightnode = layout->heightnode;
    forceheight = layout->forceheight;

    if (style->height.unit == CSS_UNIT_PERCENT)
    {

        layout->heightnode = absolute->node;
        layout->forceheight = resolve(&style->height, ch) + ((style->borderbox) ? 0 : style->borderwidth[CSS_TOP] + style->borderwidth[CSS_BOTTOM] + resolve(&style->padding[CSS_TOP], cw) + resolve(&style->padding[CSS_BOTTOM], cw));

    }

    else if (style->height.unit == CSS_UNIT_AUTO && hastop && hasbottom)
    {

        layout->heightnode = absolute->node;
        layout->forceheight = max(ch - resolve(&style->inset[CSS_TOP], ch) - resolve(&style->inset[CSS_BOTTOM], ch) - mt - mb, 0);

    }

    if (!haswidth && style->width.unit != CSS_UNIT_FIT && hasleft && hasright && !isreplaced(layout, absolute->node))
        width = max(cw - left - right - ml - mr, 0);
    else
        width = measure(layout, absolute->node, (haswidth) ? cw : max(cw - left - right, 0));

    if (absolute->gridded && absolute->parent == container)
    {

        absolute->x = cx;
        absolute->y = cy;

    }

    x = (hasleft) ? cx + left : (hasright) ? cx + cw - right - ml - width - mr : absolute->x;

    if (hasleft && hasright && style->margin[CSS_LEFT].unit == CSS_UNIT_AUTO && style->margin[CSS_RIGHT].unit == CSS_UNIT_AUTO)
        x += max(cw - left - right - width, 0) / 2;

    y = ((hastop) ? cy + resolve(&style->inset[CSS_TOP], ch) : absolute->y) + mt;

    if (absolute->parent && getstyle(layout, absolute->parent)->flexbox && !hasleft && !hasright)
        x += flexstatic(layout, absolute->parent, absolute->node, ml + width + mr, 0);

    height = placesized(layout, absolute->node, x, y, ml, mr, width);
    layout->heightnode = heightnode;
    layout->forceheight = forceheight;

    if (!hastop && hasbottom)
        translate(layout, absolute->node, fragmentstart, layout->fragmentcount, 0, cy + ch - resolve(&style->inset[CSS_BOTTOM], ch) - mb - height - y, 1);
    else if (!hastop && absolute->parent && getstyle(layout, absolute->parent)->flexbox)
        translate(layout, absolute->node, fragmentstart, layout->fragmentcount, 0, flexstatic(layout, absolute->parent, absolute->node, mt + height + mb, 1), 1);
    else if (!hastop)
        translate(layout, absolute->node, fragmentstart, layout->fragmentcount, 0, staticshift(layout, absolute->node, y - mt, mt + height + mb), 1);

    layout->extent = extent;

}

static void queuechildren(struct layout *layout, unsigned int node, int x, int y)
{

    unsigned int child;

    for (child = getnode(layout, node)->first; child; child = getnode(layout, child)->next)
    {

        if (getnode(layout, child)->type == HTML_NODE_ELEMENT && isabsolute(getstyle(layout, child)))
        {

            queueabsolute(layout, child, x, y);

            if ((getstyle(layout, node)->flexbox || getstyle(layout, node)->gridbox) && !layout->measuring && layout->absolutecount && layout->absolutes[layout->absolutecount - 1].node == child)
                layout->absolutes[layout->absolutecount - 1].parent = node;

        }

    }

}

static void placeabsolutes(struct layout *layout, unsigned int node, unsigned int start)
{

    unsigned int i = start;

    while (i < layout->absolutecount)
    {

        struct layout_absolute absolute;
        unsigned int j;

        if (findcontainer(layout, layout->absolutes[i].node) != node)
        {

            i++;

            continue;

        }

        absolute.node = layout->absolutes[i].node;
        absolute.parent = layout->absolutes[i].parent;
        absolute.gridded = layout->absolutes[i].gridded;
        absolute.arealeft = layout->absolutes[i].arealeft;
        absolute.arearight = layout->absolutes[i].arearight;
        absolute.areatop = layout->absolutes[i].areatop;
        absolute.areabottom = layout->absolutes[i].areabottom;
        absolute.x = layout->absolutes[i].x;
        absolute.y = layout->absolutes[i].y;

        for (j = i + 1; j < layout->absolutecount; j++)
        {

            layout->absolutes[j - 1].node = layout->absolutes[j].node;
            layout->absolutes[j - 1].parent = layout->absolutes[j].parent;
            layout->absolutes[j - 1].gridded = layout->absolutes[j].gridded;
            layout->absolutes[j - 1].arealeft = layout->absolutes[j].arealeft;
            layout->absolutes[j - 1].arearight = layout->absolutes[j].arearight;
            layout->absolutes[j - 1].areatop = layout->absolutes[j].areatop;
            layout->absolutes[j - 1].areabottom = layout->absolutes[j].areabottom;
            layout->absolutes[j - 1].x = layout->absolutes[j].x;
            layout->absolutes[j - 1].y = layout->absolutes[j].y;

        }

        layout->absolutecount--;

        placeabsolute(layout, node, &absolute);

    }

}

static void shiftrelative(struct layout *layout, unsigned int node, unsigned int fragmentstart, int availw)
{

    struct css_style *style = getstyle(layout, node);
    int dx = 0;
    int dy = 0;

    if (style->sticky)
        return;

    if (style->inset[CSS_LEFT].unit <= CSS_UNIT_PERCENT)
        dx = resolve(&style->inset[CSS_LEFT], availw);
    else if (style->inset[CSS_RIGHT].unit <= CSS_UNIT_PERCENT)
        dx = -resolve(&style->inset[CSS_RIGHT], availw);

    if (style->inset[CSS_TOP].unit <= CSS_UNIT_PERCENT)
        dy = resolve(&style->inset[CSS_TOP], availw);
    else if (style->inset[CSS_BOTTOM].unit <= CSS_UNIT_PERCENT)
        dy = -resolve(&style->inset[CSS_BOTTOM], availw);

    if (dx || dy)
        translate(layout, node, fragmentstart, layout->fragmentcount, dx, dy, 1);

}

static void shiftinline(struct layout *layout, unsigned int node, unsigned int fragmentstart, int availw)
{

    struct css_style *style = getstyle(layout, node);
    int dx = 0;
    int dy = 0;
    unsigned int current;
    unsigned int i;

    if (style->inset[CSS_LEFT].unit <= CSS_UNIT_PERCENT)
        dx = resolve(&style->inset[CSS_LEFT], availw);
    else if (style->inset[CSS_RIGHT].unit <= CSS_UNIT_PERCENT)
        dx = -resolve(&style->inset[CSS_RIGHT], availw);

    if (style->inset[CSS_TOP].unit <= CSS_UNIT_PERCENT)
        dy = resolve(&style->inset[CSS_TOP], availw);
    else if (style->inset[CSS_BOTTOM].unit <= CSS_UNIT_PERCENT)
        dy = -resolve(&style->inset[CSS_BOTTOM], availw);

    if (!dx && !dy)
        return;

    for (current = node; current; current = html_next(layout->document, current, node))
    {

        struct layout_box *box = &layout->boxes[current];

        if (box->placed)
        {

            box->x += dx;
            box->y += dy;

        }

    }

    for (i = fragmentstart; i < layout->fragmentcount; i++)
    {

        if (isinside(layout, layout->fragments[i].node, node))
        {

            layout->fragments[i].x += dx;
            layout->fragments[i].y += dy;

        }

    }

}

static void shiftinlines(struct layout *layout, unsigned int node, unsigned int fragmentstart, int availw)
{

    unsigned int current = getnode(layout, node)->first;

    while (current)
    {

        struct html_node *element = getnode(layout, current);
        unsigned int descend = element->type == HTML_NODE_ELEMENT && getstyle(layout, current)->display == CSS_DISPLAY_INLINE && !getstyle(layout, current)->sticky;

        if (descend && getstyle(layout, current)->position == CSS_POSITION_RELATIVE)
            shiftinline(layout, current, fragmentstart, availw);

        if (descend && element->first)
        {

            current = element->first;

            continue;

        }

        while (current && current != node && !getnode(layout, current)->next)
            current = getnode(layout, current)->parent;

        current = (current && current != node) ? getnode(layout, current)->next : 0;

    }

}

static int floatbottom(struct layout *layout, unsigned int start, int y)
{

    unsigned int i;

    for (i = start; i < layout->floatcount; i++)
        y = max(y, layout->floats[i].bottom);

    return y;

}

static unsigned int isflexbased(struct layout *layout, unsigned int node)
{

    unsigned int parent = getnode(layout, node)->parent;
    struct css_style *container = (parent) ? getstyle(layout, parent) : 0;

    if (!container || !container->flexbox || !container->column || layout->boxes[parent].definite || layout->heightnode == node)
        return 0;

    return getstyle(layout, node)->basis.unit != CSS_UNIT_AUTO;

}

static int heightbase(struct layout *layout, unsigned int node)
{

    unsigned int parent = getnode(layout, node)->parent;

    if (node == layout->document->html || !parent)
        return layout->viewheight;

    if (layout->boxes[parent].definite && !isflexbased(layout, parent))
        return layout->boxes[parent].definite - 1;

    return -1;

}

static int stretchmargin(struct layout *layout, unsigned int node, unsigned int side, int availw)
{

    unsigned int parent = getnode(layout, node)->parent;
    struct css_style *container = (parent) ? getstyle(layout, parent) : 0;

    if (container && !container->flexbox && !container->gridbox && !container->borderwidth[side] && !resolve(&container->padding[side], availw))
        return 0;

    return resolve(&getstyle(layout, node)->margin[side], availw);

}

static int resolveheight(struct layout *layout, unsigned int node, struct css_length *length, int availw)
{

    struct css_style *style = getstyle(layout, node);
    int vertical = style->borderwidth[CSS_TOP] + style->borderwidth[CSS_BOTTOM] + resolve(&style->padding[CSS_TOP], availw) + resolve(&style->padding[CSS_BOTTOM], availw);
    int inner = (style->borderbox) ? vertical : 0;
    int base = heightbase(layout, node);

    if (length->unit == CSS_UNIT_PX)
        return max(length->value - inner, 0);

    if (length->unit == CSS_UNIT_PERCENT && base >= 0)
        return max(resolve(length, base) - inner, 0);

    if (length->unit == CSS_UNIT_STRETCH && base >= 0)
        return max(base - stretchmargin(layout, node, CSS_TOP, availw) - stretchmargin(layout, node, CSS_BOTTOM, availw) - vertical, 0);

    return -1;

}

static int definiteheight(struct layout *layout, unsigned int node, int availw)
{

    struct css_style *style = getstyle(layout, node);
    int vertical = style->borderwidth[CSS_TOP] + style->borderwidth[CSS_BOTTOM] + resolve(&style->padding[CSS_TOP], availw) + resolve(&style->padding[CSS_BOTTOM], availw);
    int inner = (style->borderbox) ? vertical : 0;

    if (layout->heightnode == node)
        return max(layout->forceheight - vertical, 0);

    if (style->height.unit == CSS_UNIT_PX)
        return max(style->height.value - inner, 0);

    if (style->height.unit == CSS_UNIT_PERCENT || style->height.unit == CSS_UNIT_STRETCH)
        return resolveheight(layout, node, &style->height, availw);

    return -1;

}

static unsigned int findlegend(struct layout *layout, unsigned int node)
{

    struct css_style *style = getstyle(layout, node);
    unsigned int child;

    if (!cstring_match(html_getstring(layout->document, getnode(layout, node)->name), "fieldset") || style->display != CSS_DISPLAY_BLOCK || style->flexbox)
        return 0;

    for (child = getnode(layout, node)->first; child; child = getnode(layout, child)->next)
    {

        struct css_style *childstyle = getstyle(layout, child);

        if (getnode(layout, child)->type == HTML_NODE_ELEMENT && cstring_match(html_getstring(layout->document, getnode(layout, child)->name), "legend"))
            return (isvisible(childstyle) && !childstyle->floating && !isabsolute(childstyle)) ? child : 0;

    }

    return 0;

}

static int placelegend(struct layout *layout, unsigned int legend, int x, int top, int availw)
{

    struct css_style *style = getstyle(layout, legend);
    int mt = resolve(&style->margin[CSS_TOP], availw);
    int mb = resolve(&style->margin[CSS_BOTTOM], availw);

    if (style->width.unit == CSS_UNIT_FIT)
    {

        int width = measure(layout, legend, availw);

        layout->forcenode = legend;
        layout->forcewidth = width;

    }

    return mt + layoutblock(layout, legend, x, top + mt, availw) + mb;

}

static void ellipsize(struct layout *layout, unsigned int index, int right)
{

    struct layout_fragment *fragment = &layout->fragments[index];
    unsigned int owner = (getnode(layout, fragment->node)->type == HTML_NODE_TEXT) ? getnode(layout, fragment->node)->parent : fragment->node;
    struct metrics metrics = getmetrics(layout, getstyle(layout, owner));
    char *text = (fragment->type == LAYOUT_FRAGMENT_TEXT) ? layout->document->text + fragment->text : layout->text + fragment->text;
    int dots = measuretext(layout, &metrics, ELLIPSIS, 3, 0);
    unsigned int keep = fitbytes(layout, &metrics, text, fragment->length, max(right - fragment->x - dots, 0));
    unsigned int offset;

    while (keep && text[keep - 1] == ' ')
        keep--;

    offset = addtextbytes(layout, text, keep);

    if (offset == NONE || addtextbytes(layout, ELLIPSIS, 3) == NONE)
        return;

    fragment->type = LAYOUT_FRAGMENT_GENERATED;
    fragment->node = owner;
    fragment->text = offset;
    fragment->length = keep + 3;
    fragment->w = measuretext(layout, &metrics, layout->text + offset, keep + 3, 0);

}

static unsigned int istextfragment(struct layout_fragment *fragment)
{

    return (fragment->type == LAYOUT_FRAGMENT_TEXT || fragment->type == LAYOUT_FRAGMENT_GENERATED || fragment->type == LAYOUT_FRAGMENT_PLACEHOLDER) && fragment->length;

}

static void ellipsizelines(struct layout *layout, unsigned int start, int right)
{

    unsigned int i;
    int cut = 0;
    int baseline = 0;

    for (i = start; i < layout->fragmentcount; i++)
    {

        struct layout_fragment *fragment = &layout->fragments[i];
        int line = fragment->y + fragment->ascent;

        if (!istextfragment(fragment))
            continue;

        if (line != baseline)
        {

            baseline = line;
            cut = 0;

        }

        if (cut || fragment->x >= right)
        {

            fragment->length = 0;
            fragment->w = 0;

            continue;

        }

        if (fragment->x + fragment->w > right)
        {

            ellipsize(layout, i, right);

            cut = 1;

        }

    }

}

static int clamplines(struct layout *layout, unsigned int start, unsigned int lines, int top, int right, int height)
{

    unsigned int count = 0;
    unsigned int last = NONE;
    int baseline = -1;
    unsigned int i;

    for (i = start; i < layout->fragmentcount; i++)
    {

        struct layout_fragment *fragment = &layout->fragments[i];

        if (!istextfragment(fragment))
            continue;

        if (fragment->y + fragment->ascent > baseline)
        {

            baseline = fragment->y + fragment->ascent;
            count++;

            if (count > lines)
            {

                unsigned int owner = (getnode(layout, fragment->node)->type == HTML_NODE_TEXT) ? getnode(layout, fragment->node)->parent : fragment->node;
                int lineheight = getstyle(layout, owner)->lineheight;
                int leading = (lineheight > fragment->h) ? (lineheight - fragment->h) / 2 : 0;

                if (last != NONE)
                    ellipsize(layout, last, right);

                return min(height, fragment->y - leading - top);

            }

        }

        last = i;

    }

    return height;

}

static unsigned int insidenode(struct layout *layout, unsigned int node, unsigned int ancestor)
{

    while (node && node != ancestor)
        node = getnode(layout, node)->parent;

    return node == ancestor;

}

static unsigned int findcaption(struct layout *layout, unsigned int table)
{

    unsigned int caption = getnode(layout, table)->first;

    while (caption && getnode(layout, caption)->type == HTML_NODE_TEXT)
        caption = getnode(layout, caption)->next;

    return (caption && getnode(layout, caption)->tag == HTML_TAG_CAPTION && layout->boxes[caption].placed) ? caption : 0;

}

static int captionshift(struct layout *layout, unsigned int caption)
{

    struct css_style *style = getstyle(layout, caption);

    if (style->position != CSS_POSITION_RELATIVE)
        return 0;

    if (style->inset[CSS_TOP].unit <= CSS_UNIT_PERCENT)
        return resolve(&style->inset[CSS_TOP], 0);

    if (style->inset[CSS_BOTTOM].unit <= CSS_UNIT_PERCENT)
        return -resolve(&style->inset[CSS_BOTTOM], 0);

    return 0;

}

static void liftcaption(struct layout *layout, unsigned int table, struct layout_box *box, unsigned int fragmentstart)
{

    unsigned int caption = findcaption(layout, table);
    unsigned int fragmentend = fragmentstart;

    if (!caption)
        return;

    while (fragmentend < layout->fragmentcount && insidenode(layout, layout->fragments[fragmentend].node, caption))
        fragmentend++;

    if (fragmentend < layout->fragmentcount && layout->fragments[fragmentend].y < layout->boxes[caption].y)
        return;

    translate(layout, caption, fragmentstart, fragmentend, 0, box->y + captionshift(layout, caption) - layout->boxes[caption].y, 1);

}

static int layoutblock(struct layout *layout, unsigned int node, int x, int top, int availw)
{

    struct css_style *style = getstyle(layout, node);
    struct layout_box *box = &layout->boxes[node];
    int ml = resolve(&style->margin[CSS_LEFT], availw);
    int mr = resolve(&style->margin[CSS_RIGHT], availw);
    int bl = style->borderwidth[CSS_LEFT];
    int br = style->borderwidth[CSS_RIGHT];
    int bt = style->borderwidth[CSS_TOP];
    int bb = style->borderwidth[CSS_BOTTOM];
    int pl = resolve(&style->padding[CSS_LEFT], availw);
    int pr = resolve(&style->padding[CSS_RIGHT], availw);
    int pt = resolve(&style->padding[CSS_TOP], availw);
    int pb = resolve(&style->padding[CSS_BOTTOM], availw);
    int extra = bl + br + pl + pr;
    int cw = availw - ml - mr - extra;
    unsigned int constrained = 0;
    unsigned int sized = 0;
    int rowswidth = 0;
    unsigned int capped = 0;
    unsigned int wrapped = layout->wrapped;
    unsigned int floatstart = layout->floatcount;
    unsigned int floatbase = layout->floatbase;
    unsigned int absolutestart = layout->absolutecount;
    unsigned int fragmentstart = layout->fragmentcount;
    int extent = layout->extent;
    struct columns columns;
    struct flow flow;
    int contentheight;
    int trailing;
    unsigned int child;
    unsigned int legend;

    if (isreplaced(layout, node))
        return layoutreplaced(layout, node, x, top, availw);

    if (haswidth(layout, node))
    {

        cw = resolve(&style->width, availw) - ((style->borderbox) ? extra : 0);
        constrained = 1;
        sized = 1;

    }

    if (!sized && style->aspect && layout->forcenode != node && definiteheight(layout, node, availw) >= 0)
    {

        int vertical = bt + bb + resolve(&style->padding[CSS_TOP], availw) + resolve(&style->padding[CSS_BOTTOM], availw);
        unsigned int outer = style->borderbox && !style->aspectauto;
        int height = definiteheight(layout, node, availw) + ((outer) ? vertical : 0);

        cw = max((int)((long)height * (int)style->aspect / 1000) - ((outer) ? extra : 0), 0);
        constrained = 1;
        sized = 1;

    }

    if (style->maxwidth.unit == CSS_UNIT_PX || style->maxwidth.unit == CSS_UNIT_PERCENT)
    {

        int limit = resolve(&style->maxwidth, availw) - ((style->borderbox) ? extra : 0);

        if (cw > limit)
        {

            cw = limit;
            constrained = 1;
            capped = 1;

        }

    }

    if (layout->forcenode == node)
    {

        cw = layout->forcewidth - extra;
        constrained = 1;
        sized = 1;
        layout->forcenode = 0;

    }

    if (layout->marginnode == node)
    {

        ml = layout->forceleft;
        mr = layout->forceright;

    }

    if (hostsrows(layout, node))
    {

        rowswidth = computecolumns(layout, node, &columns, cw, 0);

    }

    else if (hostscells(layout, node))
    {

        computecolumns(layout, node, &columns, cw, 0);

    }

    else if (style->display == CSS_DISPLAY_TABLE || style->display == CSS_DISPLAY_ROW)
    {

        int width = computecolumns(layout, node, &columns, cw, style->width.unit == CSS_UNIT_PX || style->width.unit == CSS_UNIT_PERCENT);

        if (!(style->width.unit == CSS_UNIT_PX || style->width.unit == CSS_UNIT_PERCENT) && width < cw)
        {

            cw = width;
            constrained = 1;
            sized = 1;

        }

        if (style->tablefixed && (style->width.unit == CSS_UNIT_PX || style->width.unit == CSS_UNIT_PERCENT) && width > cw)
            cw = width;

    }

    cw = max(cw, resolve(&style->minwidth, availw) - ((style->borderbox) ? extra : 0));
    cw = max(cw, 0);

    if (constrained)
    {

        int free = availw - cw - extra;

        if (style->margin[CSS_LEFT].unit == CSS_UNIT_AUTO && style->margin[CSS_RIGHT].unit == CSS_UNIT_AUTO)
            ml = max(half(free), 0);
        else if (style->margin[CSS_LEFT].unit == CSS_UNIT_AUTO)
            ml = max(free - mr, 0);
        else if (style->margin[CSS_RIGHT].unit != CSS_UNIT_AUTO && !layout->measuring && iswebkitcentered(layout, node))
            ml += max((free - ml - mr) / 2, 0);

    }

    box->placed = 1;
    box->x = x + ml;
    box->y = top;
    box->definite = definiteheight(layout, node, availw) + 1;

    if (!box->definite && style->aspect)
        box->definite = max(((style->borderbox && !style->aspectauto) ? cw + extra : cw) * 1000 / (int)style->aspect - ((style->borderbox && !style->aspectauto) ? bt + bb + pt + pb : 0), 0) + 1;

    if (isroot(layout, node))
        layout->floatbase = floatstart;

    layout->extent = 0;

    legend = findlegend(layout, node);

    if (legend)
        bt = max(bt, placelegend(layout, legend, box->x + bl + pl, top, cw));

    initflow(layout, &flow, node, box->x + bl + pl, box->x + bl + pl + cw, top + bt + pt);

    flow.collapsed = isopen(layout, node, CSS_TOP);

    if (style->display == CSS_DISPLAY_LISTITEM && style->liststyle != CSS_LIST_NONE)
        flow.x += setmarker(layout, node, flow.left, flow.y);

    if (style->display == CSS_DISPLAY_ROW)
    {

        layoutrow(layout, &flow, node, &columns);

    }

    else if ((style->display == CSS_DISPLAY_TABLE && isrow(layout, node)) || hostscells(layout, node))
    {

        int boxx = box->x;
        int boxy = box->y;

        layoutrow(layout, &flow, node, &columns);

        flow.y += columns.spacing;
        box->x = boxx;
        box->y = boxy;

    }

    else if (style->display == CSS_DISPLAY_TABLE)
    {

        layouttable(layout, &flow, node, &columns);

    }

    else if (rowswidth)
    {

        flow.boxright = min(flow.boxright, flow.boxleft + rowswidth);
        flow.right = min(flow.right, flow.boxright);

        layouttable(layout, &flow, node, &columns);

    }

    else if (style->gridbox)
    {

        queuechildren(layout, node, flow.left, flow.y);
        layoutgrid(layout, &flow, node);

    }

    else if (style->flexbox)
    {

        queuechildren(layout, node, flow.left, flow.y);

        if (style->column)
            layoutflexcolumn(layout, &flow, node);
        else
            layoutflexrow(layout, &flow, node);

    }

    else if (getnode(layout, node)->type == HTML_NODE_TEXT)
    {

        unsigned int text;

        for (text = node; text && getnode(layout, text)->type == HTML_NODE_TEXT; text = getnode(layout, text)->next)
            layoutnode(layout, &flow, text);

        flushline(layout, &flow, 0);

    }

    else
    {

        for (child = getnode(layout, node)->first; child; child = getnode(layout, child)->next)
        {

            if (child != legend)
                layoutnode(layout, &flow, child);

        }

        flushline(layout, &flow, 0);

    }

    if (layout->marker && layout->fragments[layout->marker - 1].node == node)
        placemarker(layout, top + bt + pt + layout->fragments[layout->marker - 1].ascent);

    trailing = (isopen(layout, node, CSS_BOTTOM) && !box->definite && !(style->minheight.unit == CSS_UNIT_PX && style->minheight.value > 0)) ? flow.pending : 0;
    contentheight = max(flow.y + flow.pending - trailing - (top + bt + pt), 0);

    if (isroot(layout, node))
    {

        contentheight = max(contentheight, floatbottom(layout, floatstart, top + bt + pt) - (top + bt + pt));
        layout->floatcount = floatstart;

    }

    layout->floatbase = floatbase;

    if (!layout->measuring && style->lineclamp && style->overflow)
        contentheight = clamplines(layout, fragmentstart, style->lineclamp, top + bt + pt, box->x + bl + pl + cw, contentheight);

    if (!layout->measuring && style->ellipsis && style->overflow)
        ellipsizelines(layout, fragmentstart, box->x + bl + pl + cw);

    layout->natural = bt + pt + contentheight + pb + bb;

    if (box->definite && (style->display == CSS_DISPLAY_CELL || style->display == CSS_DISPLAY_ROW || style->display == CSS_DISPLAY_TABLE))
        contentheight = max(contentheight, box->definite - 1);
    else if (box->definite && style->aspect && !style->overflow && style->minheight.unit == CSS_UNIT_AUTO && definiteheight(layout, node, availw) < 0)
        contentheight = max(max(flow.y + ((isopen(layout, node, CSS_BOTTOM)) ? 0 : flow.pending) - (top + bt + pt), 0), box->definite - 1);
    else if (box->definite)
        contentheight = box->definite - 1;

    if (resolveheight(layout, node, &style->maxheight, availw) >= 0)
        contentheight = min(contentheight, resolveheight(layout, node, &style->maxheight, availw));

    if (resolveheight(layout, node, &style->minheight, availw) >= 0)
        contentheight = max(contentheight, resolveheight(layout, node, &style->minheight, availw));

    box->w = bl + pl + cw + pr + br;
    box->h = bt + pt + contentheight + pb + bb;

    if (style->display == CSS_DISPLAY_TABLE && !layout->measuring)
        liftcaption(layout, node, box, fragmentstart);

    if (layout->extent <= 0 && bl + pl + pr + br > 0)
        layout->extent = box->x + bl + pl + pr + br;
    else if (layout->extent > 0)
        layout->extent += pr + br;

    if (sized || (capped && layout->wrapped != wrapped))
        layout->extent = max(layout->extent, box->x + box->w);

    if (layout->extent > 0)
        layout->extent += mr;

    layout->extent = max(layout->extent, extent);

    if (!layout->measuring && (style->position != CSS_POSITION_STATIC || node == layout->document->html))
        placeabsolutes(layout, node, absolutestart);

    if (!layout->measuring)
        shiftinlines(layout, node, fragmentstart, cw);

    if (!layout->measuring && style->position == CSS_POSITION_RELATIVE)
        shiftrelative(layout, node, fragmentstart, availw);

    if (!layout->measuring && (resolve(&style->shift[0], box->w) || resolve(&style->shift[1], box->h)))
        translate(layout, node, fragmentstart, layout->fragmentcount, resolve(&style->shift[0], box->w), resolve(&style->shift[1], box->h), 1);

    layout->trailing = trailing;

    return box->h;

}

static unsigned int isstackeditem(struct layout *layout, unsigned int node)
{

    unsigned int parent = getnode(layout, node)->parent;
    unsigned int current;

    if (!getstyle(layout, node)->stacked || !parent || !(getstyle(layout, parent)->flexbox || getstyle(layout, parent)->gridbox))
        return 0;

    for (current = parent; current; current = getnode(layout, current)->parent)
    {

        struct css_style *style = getstyle(layout, current);

        if (style->turned || (style->stacked && style->position != CSS_POSITION_STATIC))
            return 0;

    }

    return 1;

}

static int stackkey(struct layout *layout, unsigned int node)
{

    for (; node; node = getnode(layout, node)->parent)
    {

        struct css_style *style = getstyle(layout, node);

        if (style->stacked && (style->position != CSS_POSITION_STATIC || isstackeditem(layout, node)))
            return style->zindex;

    }

    return 0;

}

static void setlayers(struct layout *layout)
{

    struct html_document *document = layout->document;
    unsigned int node = document->html;
    unsigned int i;

    buffer_clear(layout->layerroot, sizeof (unsigned short) * document->nodecount);

    layout->layers[0] = 0;
    layout->layerkeys[0] = 0;
    layout->layercount = 1;

    while (node)
    {

        struct html_node *element = getnode(layout, node);
        struct css_style *style = getstyle(layout, node);

        layout->layerroot[node] = layout->layerroot[element->parent];

        if (element->type == HTML_NODE_ELEMENT && (style->position != CSS_POSITION_STATIC || style->turned || isstackeditem(layout, node)) && layout->boxes[node].placed && layout->layercount < LAYOUT_LAYERS)
        {

            int key = stackkey(layout, node);
            unsigned int j = layout->layercount++;

            while (j > 0 && layout->layerkeys[j - 1] > key)
            {

                layout->layers[j] = layout->layers[j - 1];
                layout->layerkeys[j] = layout->layerkeys[j - 1];
                j--;

            }

            layout->layers[j] = node;
            layout->layerkeys[j] = key;
            layout->layerroot[node] = node;

        }

        node = html_next(document, node, document->html);

    }

    buffer_clear(layout->layer, sizeof (unsigned short) * document->nodecount);

    for (i = 0; i < layout->layercount; i++)
        layout->layer[layout->layers[i]] = i;

    for (node = document->html; node; node = html_next(document, node, document->html))
    {

        if (layout->layerroot[node] != node)
            layout->layer[node] = layout->layer[getnode(layout, node)->parent];

    }

    buffer_clear(layout->layerstart, sizeof (unsigned int) * (LAYOUT_LAYERS + 1));

    for (i = 0; i < layout->fragmentcount; i++)
        layout->layerstart[layout->layer[layout->fragments[i].node] + 1]++;

    for (i = 0; i < layout->layercount; i++)
        layout->layerstart[i + 1] += layout->layerstart[i];

    for (i = 0; i < layout->fragmentcount; i++)
        layout->layerfragments[layout->layerstart[layout->layer[layout->fragments[i].node]]++] = i;

    for (i = layout->layercount; i > 0; i--)
        layout->layerstart[i] = layout->layerstart[i - 1];

    layout->layerstart[0] = 0;

}

struct pinning
{

    int deltas[LAYOUT_PINS];

};

static unsigned int insideclip(struct layout *layout, unsigned int node)
{

    unsigned int current = getnode(layout, node)->parent;

    while (current && current != layout->document->html && current != layout->document->body)
    {

        if (getstyle(layout, current)->overflow)
            return 1;

        current = getnode(layout, current)->parent;

    }

    return 0;

}

static void collectpins(struct layout *layout)
{

    unsigned int node;

    layout->pincount = 0;

    for (node = 1; node < layout->document->nodecount && layout->pincount < LAYOUT_PINS; node++)
    {

        struct css_style *style = getstyle(layout, node);

        if (getnode(layout, node)->type != HTML_NODE_ELEMENT || !layout->boxes[node].placed)
            continue;

        if (style->position == CSS_POSITION_FIXED || (style->sticky && (style->inset[CSS_TOP].unit <= CSS_UNIT_PERCENT || style->inset[CSS_BOTTOM].unit <= CSS_UNIT_PERCENT) && !insideclip(layout, node)))
        {

            layout->pins[layout->pincount].node = node;
            layout->pins[layout->pincount].applied = 0;
            layout->pincount++;

        }

    }

}

static int pinoffset(struct layout *layout, struct layout_pin *pin, int scroll)
{

    struct css_style *style = getstyle(layout, pin->node);
    struct layout_box *box = &layout->boxes[pin->node];
    unsigned int parent = getnode(layout, pin->node)->parent;
    struct layout_box *outer = &layout->boxes[parent];
    struct css_style *outerstyle = getstyle(layout, parent);
    int origin = box->y - pin->applied;
    int target = origin;
    int top;
    int bottom;

    if (style->position == CSS_POSITION_FIXED)
        return scroll;

    if (!parent || !outer->placed)
        return 0;

    top = outer->y + outerstyle->borderwidth[CSS_TOP] + resolve(&outerstyle->padding[CSS_TOP], 0);
    bottom = outer->y + outer->h - outerstyle->borderwidth[CSS_BOTTOM] - resolve(&outerstyle->padding[CSS_BOTTOM], 0);

    if (style->inset[CSS_TOP].unit <= CSS_UNIT_PERCENT)
        target = max(origin, min(scroll + resolve(&style->inset[CSS_TOP], layout->viewheight), bottom - box->h));
    else if (style->inset[CSS_BOTTOM].unit <= CSS_UNIT_PERCENT)
        target = min(origin, max(scroll + layout->viewheight - resolve(&style->inset[CSS_BOTTOM], layout->viewheight) - box->h, top));

    return target - origin;

}

static int pinshift(struct layout *layout, unsigned int node, struct pinning *pinning)
{

    int shift = 0;
    unsigned int i;

    while (node)
    {

        if (getstyle(layout, node)->position == CSS_POSITION_FIXED || getstyle(layout, node)->sticky)
        {

            for (i = 0; i < layout->pincount; i++)
            {

                if (layout->pins[i].node == node)
                    shift += pinning->deltas[i];

            }

        }

        node = getnode(layout, node)->parent;

    }

    return shift;

}

void layout_scroll(struct layout *layout, int scroll)
{

    struct pinning pinning;
    unsigned int moved = 0;
    unsigned int node;
    unsigned int i;

    for (i = 0; i < layout->pincount; i++)
    {

        pinning.deltas[i] = pinoffset(layout, &layout->pins[i], scroll) - layout->pins[i].applied;
        moved |= pinning.deltas[i] != 0;

    }

    if (!moved)
        return;

    for (i = 0; i < layout->fragmentcount; i++)
    {

        layout->fragments[i].y += pinshift(layout, layout->fragments[i].node, &pinning);

    }

    for (node = 1; node < layout->document->nodecount; node++)
    {

        if (layout->boxes[node].placed)
            layout->boxes[node].y += pinshift(layout, node, &pinning);

    }

    for (i = 0; i < layout->pincount; i++)
        layout->pins[i].applied += pinning.deltas[i];

}

void layout_document(struct layout *layout, unsigned int width, unsigned int height)
{

    struct html_document *document = layout->document;
    unsigned int node;
    unsigned int i;

    layout->fragmentcount = 0;
    layout->itemcount = 0;
    layout->textcount = 0;
    layout->marker = 0;
    layout->markerdepth = 0;
    layout->atomicdepth = 0;
    layout->measuring = 0;
    layout->truncated = 0;
    layout->minimum = 0;
    layout->forcenode = 0;
    layout->heightnode = 0;
    layout->autonode = 0;
    layout->wrapped = 0;
    layout->wrapedge = 0x7FFFFFFF;
    layout->edgewraps = 0;
    layout->flexcount = 0;
    layout->griddepth = 0;
    layout->floatcount = 0;
    layout->floatbase = 0;
    layout->absolutecount = 0;
    layout->extent = 0;
    layout->height = 0;
    layout->viewheight = height;
    layout->full = 0;

    for (node = 0; node < document->nodecount; node++)
    {

        layout->boxes[node].placed = 0;
        layout->boxes[node].definite = 0;
        layout->measures[node].availw = -1;

    }

    if (document->html && isvisible(getstyle(layout, document->html)))
        layout->height = layoutblock(layout, document->html, 0, 0, width);

    for (i = 0; i < layout->fragmentcount; i++)
        layout->height = max(layout->height, layout->fragments[i].y + layout->fragments[i].h);

    setlayers(layout);
    collectpins(layout);

}

static unsigned int findanchor(struct layout *layout, unsigned int node)
{

    while (node)
    {

        if (getnode(layout, node)->tag == HTML_TAG_A && html_getattribute(layout->document, node, "href"))
            return node;

        node = getnode(layout, node)->parent;

    }

    return 0;

}

static unsigned int ishittable(struct layout *layout, unsigned int node)
{

    struct css_style *style = getstyle(layout, node);

    return !style->nopointer && !style->hidden;

}

static unsigned int hitfragment(struct layout *layout, unsigned int layer, int x, int y)
{

    unsigned int i;

    for (i = layout->layerstart[layer]; i < layout->layerstart[layer + 1]; i++)
    {

        struct layout_fragment *fragment = &layout->fragments[layout->layerfragments[i]];
        unsigned int owner = (fragment->type == LAYOUT_FRAGMENT_TEXT) ? getnode(layout, fragment->node)->parent : fragment->node;
        int slop = fragment->h / 4;

        if (!ishittable(layout, owner))
            continue;

        if (x >= fragment->x && x < fragment->x + fragment->w && y >= fragment->y - slop && y < fragment->y + fragment->h + slop)
            return layout->layerfragments[i] + 1;

    }

    return 0;

}

static unsigned int hitbox(struct layout *layout, unsigned int layer, int x, int y)
{

    unsigned int found = 0;
    unsigned int node;

    for (node = 1; node < layout->document->nodecount; node++)
    {

        struct layout_box *box = &layout->boxes[node];

        if (layout->layer[node] == layer && box->placed && ishittable(layout, node) && x >= box->x && x < box->x + box->w && y >= box->y && y < box->y + box->h)
            found = node;

    }

    return found;

}

unsigned int layout_findnode(struct layout *layout, int x, int y)
{

    unsigned int i;

    for (i = layout->layercount; i > 0; i--)
    {

        unsigned int layer = i - 1;
        unsigned int fragment = hitfragment(layout, layer, x, y);
        unsigned int box;

        if (fragment)
            return (layout->fragments[fragment - 1].type == LAYOUT_FRAGMENT_TEXT) ? getnode(layout, layout->fragments[fragment - 1].node)->parent : layout->fragments[fragment - 1].node;

        box = hitbox(layout, layer, x, y);

        if (box)
            return box;

    }

    return 0;

}

unsigned int layout_findlink(struct layout *layout, int x, int y)
{

    unsigned int node = layout_findnode(layout, x, y);

    return (node) ? findanchor(layout, node) : 0;

}

int layout_tabletop(struct layout *layout, unsigned int node)
{

    unsigned int caption = findcaption(layout, node);
    struct layout_box *box = &layout->boxes[caption];

    if (!caption || box->y - captionshift(layout, caption) != layout->boxes[node].y)
        return layout->boxes[node].y;

    return box->y - captionshift(layout, caption) + box->h + resolve(&getstyle(layout, caption)->margin[CSS_BOTTOM], layout->boxes[node].w);

}

unsigned int layout_findlegend(struct layout *layout, unsigned int node)
{

    return findlegend(layout, node);

}

