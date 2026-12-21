#include <fudge.h>
#include <abi.h>
#include "config.h"
#include "util.h"
#include "text.h"
#include "attr.h"
#include "widget.h"
#include "strpool.h"
#include "pool.h"
#include "record.h"
#include "blit.h"
#include "cmap.h"
#include "render.h"

#define INFINITY                        0xFFFF
#define STRETCH_NONE                    0
#define STRETCH_HORIZONTAL              1
#define STRETCH_VERTICAL                2
#define STRETCH_BOTH                    3
#define NUM_CALLS                       32
#define SHADE_NORMAL                    0
#define SHADE_HOVER                     1
#define SHADE_FOCUS                     2
#define SHADE_DISABLED                  3

struct area
{

    struct util_position position0;
    struct util_position position2;

};

struct calls
{

    struct util_size (*getsize)(struct widget *widget, struct util_size *limit, struct util_position *rowstart);
    void (*place)(struct widget *widget);
    void (*render)(struct blit_display *display, struct widget *widget, int line, int x0, int x2);

};

struct flow
{

    struct util_position offset;
    struct util_position rowstart;
    int pending;

};

struct damaged
{

    struct widget *widget;
    unsigned int scrollbar;
    int x0;
    int x2;
    int y0;
    int y2;

};

struct placeinfo
{

    unsigned int spans;
    unsigned int width;
    struct util_size total;
    struct util_size freesize;

};

struct spanshare
{

    unsigned int freew;
    unsigned int freeh;
    unsigned int total;
    unsigned int placed;

};

static unsigned int hasdamage;
static struct area area;
static struct util_position zeroposition;
static struct util_size zerosize;
static unsigned int measurespans;
static unsigned int measureminimum;
static unsigned int measureclipped;
static struct util_position mouse;
static unsigned int mousetype;
static unsigned int unit;
static struct calls calls[NUM_CALLS];
static struct widget *hoverwidget;
static struct widget *focusedwidget;
static struct widget *focusedwindow;

static unsigned int isfocused(struct widget *widget)
{

    return widget == focusedwidget || widget == focusedwindow;

}

static unsigned int isinfocusedwindow(struct widget *widget)
{

    while (widget && widget->type != WIDGET_TYPE_WINDOW)
        widget = widget->parent;

    return widget && widget == focusedwindow;

}

static unsigned int isscrollablex(struct widget *widget)
{

    return widget_isscrollable(widget) || widget_iseditable(widget);

}

static unsigned int getshade(struct widget *widget)
{

    if (widget->attributes.mode != ATTR_MODE_DISABLED)
    {

        if (!isfocused(widget))
        {

            if (widget == hoverwidget)
                return SHADE_HOVER;

        }

        else
        {

            return SHADE_FOCUS;

        }

    }

    else
    {

        return SHADE_DISABLED;

    }

    return SHADE_NORMAL;

}

static unsigned int getframecolor(unsigned int shade)
{

    switch (shade)
    {

    case SHADE_FOCUS:
        return cmap_tint(cmap_get(CMAP_FRAME), 4);

    }

    return cmap_get(CMAP_FRAME);

}

static void blithover(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int shade)
{

    if (shade == SHADE_HOVER && line > region->position.y && line < region->position.y + (int)region->size.h - 1)
        blit_tintline(display, cmap_get(CMAP_TINT), util_max(x0, region->position.x + 1), util_min(x2, region->position.x + (int)region->size.w - 1));

}

static void blithoverframe(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int shade)
{

    unsigned int color = cmap_get(CMAP_TINT);
    int top = region->position.y + 1;
    int bottom = region->position.y + (int)region->size.h - 2;
    int left = region->position.x + 1;
    int right = region->position.x + (int)region->size.w - 2;

    if (shade == SHADE_HOVER && line >= top && line <= bottom)
    {

        if (line == top || line == bottom)
        {

            blit_tintline(display, color, util_max(x0, left), util_min(x2, right + 1));

        }

        else
        {

            blit_tintline(display, color, util_max(x0, left), util_min(x2, left + 1));
            blit_tintline(display, color, util_max(x0, right), util_min(x2, right + 1));

        }

    }

}

static void blitraised(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int base, unsigned int lift, unsigned int shade)
{

    unsigned int frame = (shade == SHADE_FOCUS) ? cmap_tint(base, lift + 4) : cmap_tint(base, lift);

    blit_frame(display, region, line, x0, x2, frame, cmap_shade(base, 2), base);
    blithover(display, region, line, x0, x2, shade);

}

static void blitsunken(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int frame)
{

    unsigned int body = cmap_shade(cmap_get(CMAP_BACKGROUND), 2);

    blit_frame(display, region, line, x0, x2, frame, cmap_shade(body, 2), body);

}

static unsigned int gettextcolor(unsigned int shade)
{

    switch (shade)
    {

    case SHADE_FOCUS:
        return cmap_tint(cmap_get(CMAP_TEXTCOLOR), 16);

    case SHADE_DISABLED:
        return cmap_shade(cmap_get(CMAP_TEXTCOLOR), 4);

    }

    return cmap_get(CMAP_TEXTCOLOR);

}

static unsigned int isindisabled(struct widget *widget)
{

    while (widget && widget->attributes.mode != ATTR_MODE_DISABLED)
        widget = widget->parent;

    return widget != 0;

}

static unsigned int isinselecteditem(struct widget *widget)
{

    while (widget && widget->type != WIDGET_TYPE_ITEM)
        widget = widget->parent;

    return widget && widget->selected;

}

unsigned int render_getdirection(unsigned int flow)
{

    switch (flow)
    {

    case ATTR_FLOW_HORIZONTAL:
    case ATTR_FLOW_HORIZONTALSTRETCH:
        return RENDER_DIRECTION_HORIZONTAL;

    case ATTR_FLOW_VERTICAL:
    case ATTR_FLOW_VERTICALSTRETCH:
        return RENDER_DIRECTION_VERTICAL;

    }

    return RENDER_DIRECTION_NONE;

}

static unsigned int getstretch(unsigned int flow)
{

    switch (flow)
    {

    case ATTR_FLOW_STRETCH:
        return STRETCH_BOTH;

    case ATTR_FLOW_HORIZONTALSTRETCH:
        return STRETCH_VERTICAL;

    case ATTR_FLOW_VERTICALSTRETCH:
        return STRETCH_HORIZONTAL;

    }

    return STRETCH_NONE;

}

static void advance(struct widget *widget, struct widget *child, unsigned int direction, struct util_size *size, struct flow *flow)
{

    switch (direction)
    {

    case RENDER_DIRECTION_HORIZONTAL:
        flow->offset.x += size->w + render_unit(widget->attributes.spacing);

        break;

    case RENDER_DIRECTION_VERTICAL:
        if (child->attributes.display == ATTR_DISPLAY_INLINE)
        {

            flow->offset.y += child->rowstop.y;
            flow->pending = size->h - child->rowstop.y;

        }

        else
        {

            flow->offset.y += size->h + render_unit(widget->attributes.spacing);

        }

        break;

    }

    flow->rowstart = (child->attributes.display == ATTR_DISPLAY_INLINE) ? child->rowstop : zeroposition;

}

static struct flow initflow(void)
{

    struct flow flow;

    flow.offset = zeroposition;
    flow.rowstart = zeroposition;
    flow.pending = 0;

    return flow;

}

static void startchild(struct widget *child, struct flow *flow)
{

    if (child->attributes.display != ATTR_DISPLAY_INLINE)
    {

        flow->offset.y += flow->pending;
        flow->pending = 0;

    }

}

static struct util_size childrengetsize(struct widget *widget, struct util_size *limit)
{

    unsigned int direction = render_getdirection(widget->attributes.flow);
    unsigned int padding = render_unit(widget->attributes.padding);
    struct util_size inner = util_size_sub(limit, padding * 2, padding * 2);
    struct flow flow = initflow();
    struct util_size total = zerosize;
    struct list_item *current = 0;

    while ((current = pool_nextin(current, widget)))
    {

        struct widget *child = current->data;
        struct util_size climit;
        struct util_size csize;

        if (!widget_isshown(child))
            continue;

        startchild(child, &flow);

        climit = util_size_sub(&inner, flow.offset.x, flow.offset.y);
        csize = calls[child->type].getsize(child, &climit, &flow.rowstart);

        if (widget_hasscrollbar(child))
            csize.w = util_min(csize.w + CONFIG_SCROLL_WIDTH, climit.w);

        if (measureminimum && child->type == WIDGET_TYPE_MEDIA)
        {

            unsigned int stretch = getstretch(widget->attributes.flow);

            if (measureclipped || (stretch & STRETCH_HORIZONTAL))
                csize.w = 0;

            if (stretch & STRETCH_VERTICAL)
                csize.h = 0;

        }

        if (child->attributes.span && !measurespans)
        {

            switch (direction)
            {

            case RENDER_DIRECTION_HORIZONTAL:
                csize.w = 0;

                break;

            case RENDER_DIRECTION_VERTICAL:
                csize.h = 0;

                break;

            }

        }

        total.w = util_clamp(util_max(total.w, csize.w + flow.offset.x), 0, inner.w);
        total.h = util_clamp(util_max(total.h, csize.h + flow.offset.y), 0, inner.h);

        advance(widget, child, direction, &csize, &flow);

    }

    return util_size(total.w + padding * 2, total.h + padding * 2);

}

static unsigned int getspanlength(struct spanshare *share, unsigned int free, unsigned int span)
{

    if (!share->total)
        return 0;

    return free * (share->placed + span) / share->total - free * share->placed / share->total;

}

static struct util_region getplacement(struct widget *widget, struct widget *child, struct util_position *offset, struct util_position *rowstart, struct spanshare *share)
{

    unsigned int stretch = getstretch(widget->attributes.flow);
    struct util_size climit = util_size_sub(&widget->cplacement.size, offset->x, offset->y);
    struct util_region placement;
    struct util_size size;

    placement.position = util_position_add(&widget->cplacement.position, offset->x, offset->y);
    placement.size = size = calls[child->type].getsize(child, &climit, rowstart);

    if (widget_hasscrollbar(child))
        placement.size.w = size.w = util_min(size.w + CONFIG_SCROLL_WIDTH, climit.w);

    if (child->attributes.span)
    {

        unsigned int direction = render_getdirection(widget->attributes.flow);

        switch (direction)
        {

        case RENDER_DIRECTION_HORIZONTAL:
            placement.size.w = getspanlength(share, share->freew, child->attributes.span);

            break;

        case RENDER_DIRECTION_VERTICAL:
            placement.size.h = getspanlength(share, share->freeh, child->attributes.span);

            break;

        }

    }

    switch (stretch)
    {

    case STRETCH_HORIZONTAL:
        placement.size.w = climit.w;

        break;

    case STRETCH_VERTICAL:
        placement.size.h = climit.h;

        break;

    case STRETCH_BOTH:
        placement.size.w = climit.w;
        placement.size.h = climit.h;

        break;

    }

    if (isscrollablex(widget))
        placement.size.w = util_max(placement.size.w, size.w);

    return placement;

}

static void place(struct widget *widget, struct util_region *placement, struct util_region *clip);

static void hide(struct widget *widget)
{

    struct list_item *current = 0;

    widget->placement = util_region(0, 0, 0, 0);
    widget->cplacement = widget->placement;
    widget->clip = widget->placement;
    widget->cclip = widget->placement;

    while ((current = pool_nextin(current, widget)))
        hide(current->data);

}

static struct placeinfo placechildren(struct widget *widget, struct spanshare *share, unsigned int measure)
{

    unsigned int direction = render_getdirection(widget->attributes.flow);
    struct flow flow = initflow();
    struct list_item *current = 0;
    struct placeinfo info;

    info.spans = 0;
    info.width = 0;
    info.total = zerosize;
    info.freesize = zerosize;

    if (widget->type == WIDGET_TYPE_EACH && direction == RENDER_DIRECTION_HORIZONTAL)
        flow.offset.x = widget->rowfirst * widget->rowstride;
    else if (widget->type == WIDGET_TYPE_EACH)
        flow.offset.y = widget->rowfirst * widget->rowstride;

    while ((current = pool_nextin(current, widget)))
    {

        struct widget *child = current->data;
        struct util_region cplacement;

        if (!widget_isshown(child))
        {

            if (!measure)
                hide(child);

            continue;

        }

        startchild(child, &flow);

        cplacement = getplacement(widget, child, &flow.offset, &flow.rowstart, share);
        share->placed += child->attributes.span;

        if (measure)
        {

            if (child->attributes.display == ATTR_DISPLAY_FIXED)
                cplacement.size = child->size;

        }

        else
        {

            place(child, &cplacement, &widget->cclip);

            cplacement.size = child->placement.size;

        }

        info.spans += child->attributes.span;
        info.width = util_max(info.width, cplacement.size.w + flow.offset.x);
        info.total.w = util_clamp(util_max(info.total.w, cplacement.size.w + flow.offset.x), 0, widget->cplacement.size.w);
        info.total.h = util_clamp(util_max(info.total.h, cplacement.size.h + flow.offset.y), 0, widget->cplacement.size.h);

        advance(widget, child, direction, &cplacement.size, &flow);

    }

    info.freesize = util_size_sub(&widget->cplacement.size, info.total.w, info.total.h);

    return info;

}

struct util_region render_getcursor(struct widget *widget, unsigned int index)
{

    struct widget *text = pool_gettextat(widget, index);

    if (text)
    {

        unsigned int length = pool_gettextoffset(widget, index);
        struct text_font *font = pool_getfont(text->attributes.weight);
        char *label = strpool_getstring(text->attributes.label);
        unsigned int total = strpool_getcstringlength(text->attributes.label);
        unsigned int maxw = widget->cplacement.size.w - (text->placement.position.x - widget->cplacement.position.x);
        struct text_info info = text_info(font, label, length, text->attributes.wrap, maxw, text->rowstart.x);
        unsigned int num = info.lastrow.y / font->lineheight;
        int offx = (num) ? 0 : text->rowstart.x;
        struct text_rowinfo rowinfo;
        int x;

        rowinfo.width = 0;
        rowinfo.lineheight = font->lineheight;

        text_getrowinfo(&rowinfo, font, label, total, text->attributes.wrap, util_max((int)text->placement.size.w - offx, 0), text_getrowstart(font, label, total, 0, 0, num, text->attributes.wrap, text->placement.size.w, text->rowstart.x));

        x = text_getrowx(&rowinfo, text->attributes.halign, text->placement.size.w - offx) + offx + (info.lastrow.x - offx);

        return util_region(text->placement.position.x + x, text->placement.position.y + info.lastrow.y, CONFIG_CURSOR_WIDTH, font->lineheight);

    }

    return util_region(0, 0, 0, 0);

}

static void placecursor(struct widget *widget)
{

    struct util_region cursor = render_getcursor(widget, widget->cursor);

    widget->cursorposition = cursor.position;
    widget->cursorsize = cursor.size;

}

static unsigned int hasspans(struct widget *widget)
{

    struct list_item *current = 0;

    while ((current = pool_nextin(current, widget)))
    {

        struct widget *child = current->data;

        if (child->attributes.span && widget_isshown(child))
            return 1;

    }

    return 0;

}

static void clipcontent(struct widget *widget)
{

    struct util_region content;

    switch (widget->type)
    {

    case WIDGET_TYPE_LAYOUT:
    case WIDGET_TYPE_SELECT:
        return;

    case WIDGET_TYPE_WINDOW:
        content = widget->cplacement;

        break;

    default:
        {

            int left = widget->cplacement.position.x + widget->scroll.x - widget->placement.position.x;
            int top = widget->cplacement.position.y + ((widget->attributes.extent) ? 0 : widget->scroll.y) - widget->placement.position.y;

            content = util_region(widget->placement.position.x + left, widget->placement.position.y + top, widget->cplacement.size.w, util_max((int)widget->placement.size.h - top * 2, 0));

        }

        break;

    }

    widget->cclip = util_region_intersection(&content, &widget->cclip);

}

static void placethumb(struct widget *widget, int view)
{

    int track = util_max((int)widget->placement.size.h - CONFIG_FRAME_HEIGHT * 2, 0);
    int x = widget->placement.position.x + (int)widget->placement.size.w - CONFIG_FRAME_WIDTH - CONFIG_SCROLL_WIDTH;

    widget->thumb = util_region(x, widget->placement.position.y + CONFIG_FRAME_HEIGHT, CONFIG_SCROLL_WIDTH, track);

    if (widget->scrollmax > 0 && view > 0)
    {

        widget->thumb.size.h = util_clamp(track * view / (view + widget->scrollmax), util_min(CONFIG_SCROLL_MINIMUM, track), track);
        widget->thumb.position.y += (track - (int)widget->thumb.size.h) * widget->scroll.y / widget->scrollmax;

    }

}

static void place(struct widget *widget, struct util_region *placement, struct util_region *clip)
{

    unsigned int padding = render_unit(widget->attributes.padding);
    struct placeinfo info;
    struct spanshare share;

    if (widget->attributes.display == ATTR_DISPLAY_FIXED)
    {

        widget->placement.position = widget->position;
        widget->placement.size = widget->size;

    }

    else
    {

        widget->placement.position = placement->position;
        widget->placement.size = placement->size;

    }

    widget->clip.position = clip->position;
    widget->clip.size = clip->size;
    widget->cclip.position = clip->position;
    widget->cclip.size = clip->size;
    widget->textrow = 0;
    widget->textoffset = 0;
    widget->textcached = 0;
    widget->texttopcached = 0;

    widget->cplacement = widget->placement;

    if (calls[widget->type].place)
        calls[widget->type].place(widget);

    if (isscrollablex(widget))
        widget->cplacement.position.x -= widget->scroll.x;

    if (widget_isscrollable(widget))
    {

        if (!widget->attributes.extent)
            widget->cplacement.position.y -= widget->scroll.y;

        widget->cplacement.size.h = INFINITY;

        if (widget_hasscrollbar(widget))
            widget->cplacement.size.w = util_max((int)widget->cplacement.size.w - CONFIG_SCROLL_WIDTH, 0);

        widget->cclip = util_region_intersection(&widget->cclip, &widget->placement);

    }

    widget->cplacement.position = util_position_add(&widget->cplacement.position, padding, padding);
    widget->cplacement.size = util_size_sub(&widget->cplacement.size, padding * 2, padding * 2);

    clipcontent(widget);

    share.freew = 0;
    share.freeh = 0;
    share.total = 0;
    share.placed = 0;

    if (hasspans(widget))
    {

        info = placechildren(widget, &share, 1);
        share.freew = info.freesize.w;
        share.freeh = info.freesize.h;
        share.total = info.spans;
        share.placed = 0;

    }

    info = placechildren(widget, &share, 0);

    if (widget->type == WIDGET_TYPE_BOX)
        placecursor(widget);

    if (isscrollablex(widget))
    {

        struct util_region view = widget_getview(widget);
        struct util_position scroll = widget->scroll;
        int scrollmaxx = (info.width > view.size.w) ? (int)(info.width + widget->cursorsize.w - view.size.w) : 0;

        if (widget->followcursor && widget->cursorsize.h)
        {

            struct util_region cursor = util_region(widget->cursorposition.x, widget->cursorposition.y, widget->cursorsize.w, widget->cursorsize.h);

            widget_scrollto(widget, &cursor);

        }

        widget->followcursor = 0;
        widget->scrollmax = (widget_isscrollable(widget)) ? util_max(0, (int)((widget->attributes.extent) ? widget->attributes.extent : info.total.h) - (int)view.size.h) : 0;
        widget->scroll.x = util_clamp(widget->scroll.x, 0, scrollmaxx);
        widget->scroll.y = util_clamp(widget->scroll.y, 0, widget->scrollmax);

        if (widget->scroll.x == scroll.x && widget->scroll.y == scroll.y)
        {

            if (widget_hasscrollbar(widget))
                placethumb(widget, view.size.h);

        }

        else
        {

            place(widget, placement, clip);

        }

    }

}

static struct util_size textsize(struct widget *widget, struct util_size *limit, struct util_position *rowstart)
{

    struct text_font *font = pool_getfont(widget->attributes.weight);
    char *label = strpool_getstring(widget->attributes.label);
    unsigned int length = strpool_getcstringlength(widget->attributes.label);
    struct text_info info = text_info(font, label, length, widget->attributes.wrap, limit->w, rowstart->x);

    if (widget->attributes.display == ATTR_DISPLAY_INLINE)
    {

        widget->rowstart.x = rowstart->x;
        widget->rowstart.y = rowstart->y;
        widget->rowstop = info.lastrow;

    }

    if ((measureminimum && widget->attributes.wrap != ATTR_WRAP_NONE) || (measureclipped && widget->attributes.wrap == ATTR_WRAP_NONE))
    {

        struct text_info narrow = text_info(font, label, length, (widget->attributes.wrap == ATTR_WRAP_NONE) ? ATTR_WRAP_CHAR : widget->attributes.wrap, 1, 0);

        return util_size(narrow.width, info.height);

    }

    return util_size(info.width, info.height);

}

static struct util_size getsizebutton(struct widget *widget, struct util_size *limit, struct util_position *rowstart)
{

    unsigned int side = pool_getfont(widget->attributes.weight)->lineheight;
    struct util_size padding = util_size(CONFIG_BUTTON_PADDING_WIDTH * 2, CONFIG_BUTTON_PADDING_HEIGHT * 2);
    struct util_size label = (widget->attributes.source) ? util_size(side, side) : textsize(widget, limit, rowstart);

    return util_size_union(&label, &padding);

}

static struct util_size getsizechildren(struct widget *widget, struct util_size *limit, struct util_position *rowstart)
{

    return childrengetsize(widget, limit);

}

static struct util_size getsizeeach(struct widget *widget, struct util_size *limit, struct util_position *rowstart)
{

    struct util_size size = getsizechildren(widget, limit, rowstart);

    if (widget->rowstride)
    {

        unsigned int records = record_count(widget->source, strpool_getstring(widget->attributes.data));
        unsigned int rows = util_max(records, widget->rowfirst + widget->rowcount);
        unsigned int length = widget->rowstride * rows + render_unit(widget->attributes.padding) * 2;

        if (render_getdirection(widget->attributes.flow) == RENDER_DIRECTION_HORIZONTAL)
            size.w = util_min(length, limit->w);
        else
            size.h = util_min(length, limit->h);

    }

    return size;

}

static struct util_size getsizefixed(struct widget *widget, struct util_size *limit, struct util_position *rowstart)
{

    return widget->size;

}

static struct util_size getsizemedia(struct widget *widget, struct util_size *limit, struct util_position *rowstart)
{

    return util_size(widget->attributes.width, widget->attributes.height);

}

static struct util_size getsizeicon(struct widget *widget, struct util_size *limit, struct util_position *rowstart)
{

    unsigned int side = pool_getfont(widget->attributes.weight)->lineheight;

    return util_size(side, side);

}

static unsigned int getlinesize(struct widget *widget)
{

    return pool_getfont(widget->attributes.weight)->lineheight + render_unit(widget->attributes.padding) * 2;

}

static struct util_size getsizebox(struct widget *widget, struct util_size *limit, struct util_position *rowstart)
{

    struct util_size border = util_size(CONFIG_FRAME_WIDTH * 2, CONFIG_FRAME_HEIGHT * 2);
    struct util_size inner = util_size_sub(limit, border.w, border.h);
    unsigned int line = getlinesize(widget);
    unsigned int clipped = measureclipped;
    struct util_size csize;

    measureclipped = clipped || widget_isscrollable(widget) || (measureminimum && widget_iseditable(widget));
    csize = childrengetsize(widget, &inner);
    measureclipped = clipped;

    if (widget->attributes.mode == ATTR_MODE_EDIT)
        csize.h = util_max(csize.h, line);

    if (measureminimum && widget_isscrollable(widget))
        csize.h = util_min(csize.h, line);

    return util_size_union(&csize, &border);

}

static struct util_size getsizepanel(struct widget *widget, struct util_size *limit, struct util_position *rowstart)
{

    struct util_size border = util_size(CONFIG_FRAME_WIDTH * 2, CONFIG_FRAME_HEIGHT * 2);
    struct util_size inner = util_size_sub(limit, border.w, border.h);
    struct util_size csize = childrengetsize(widget, &inner);

    if (measureminimum && widget_isscrollable(widget))
        csize.h = util_min(csize.h, getlinesize(widget));

    return util_size_union(&csize, &border);

}

static struct util_size getsizecycle(struct widget *widget, struct util_size *limit, struct util_position *rowstart)
{

    struct util_size padding = util_size(CONFIG_BUTTON_PADDING_WIDTH * 4 + CONFIG_SELECT_ARROW_WIDTH * 2, CONFIG_BUTTON_PADDING_HEIGHT * 2);
    struct util_size label = textsize(widget, limit, rowstart);

    return util_size_union(&label, &padding);

}

static struct util_size getsizeselect(struct widget *widget, struct util_size *limit, struct util_position *rowstart)
{

    struct util_size padding = util_size(CONFIG_BUTTON_PADDING_WIDTH * 3 + CONFIG_SELECT_ARROW_WIDTH, CONFIG_BUTTON_PADDING_HEIGHT * 2);
    struct util_size label = textsize(widget, limit, rowstart);

    return util_size_union(&label, &padding);

}

static void placebox(struct widget *widget)
{

    struct util_region inner = util_region(widget->placement.position.x + CONFIG_FRAME_WIDTH, widget->placement.position.y + CONFIG_FRAME_HEIGHT, widget->placement.size.w - CONFIG_FRAME_WIDTH * 2, widget->placement.size.h - CONFIG_FRAME_HEIGHT * 2);

    widget->cclip = util_region_intersection(&inner, &widget->clip);
    widget->clip = util_region_intersection(&widget->placement, &widget->clip);
    widget->cplacement = inner;

}

static void placepanel(struct widget *widget)
{

    widget->cplacement.position = util_position_add(&widget->placement.position, CONFIG_FRAME_WIDTH, CONFIG_FRAME_HEIGHT);
    widget->cplacement.size = util_size_sub(&widget->placement.size, CONFIG_FRAME_WIDTH * 2, CONFIG_FRAME_HEIGHT * 2);

}

static unsigned int hasitems(struct widget *widget)
{

    struct list_item *current = 0;

    while ((current = pool_nextin(current, widget)))
    {

        struct widget *child = current->data;

        if (widget_isshown(child) && (child->type == WIDGET_TYPE_ITEM || hasitems(child)))
            return 1;

    }

    return 0;

}

static void placeselect(struct widget *widget)
{

    int top = widget->placement.position.y + widget->placement.size.h;
    int right = widget->clip.position.x + widget->clip.size.w;
    int bottom = widget->clip.position.y + widget->clip.size.h;

    widget->cplacement = util_region(widget->placement.position.x, top, util_max(right - widget->placement.position.x, 0), util_max(bottom - top, 0));

    if (!isfocused(widget) || !hasitems(widget))
        widget->clip = util_region_intersection(&widget->placement, &widget->clip);

    widget->cclip = widget->clip;

}

static void placewindow(struct widget *widget)
{

    widget->clip = widget->placement;
    widget->cclip = widget->clip;
    widget->cplacement = util_region(widget->placement.position.x, widget->placement.position.y + CONFIG_WINDOW_BUTTON_HEIGHT, widget->placement.size.w, widget->placement.size.h - CONFIG_WINDOW_BUTTON_HEIGHT);

}

static void textrender(struct blit_display *display, struct widget *widget, struct util_region *placement, unsigned int color, int x0, int x2, int offx, struct util_size *padding, int num, int line)
{

    struct text_font *font = pool_getfont(widget->attributes.weight);
    char *label = strpool_getstring(widget->attributes.label);
    unsigned int length = strpool_getcstringlength(widget->attributes.label);
    int rowx = (num) ? 0 : offx;
    unsigned int icurrent;

    if ((unsigned int)num < widget->textrow)
    {

        widget->textrow = 0;
        widget->textoffset = 0;
        widget->textcached = 0;

    }

    if ((unsigned int)num != widget->textrow)
        widget->textcached = 0;

    icurrent = text_getrowstart(font, label, length, widget->textrow, widget->textoffset, num, widget->attributes.wrap, placement->size.w, offx);
    widget->textrow = num;
    widget->textoffset = icurrent;

    if (icurrent < length)
    {

        struct text_rowinfo *rowinfo = &widget->textrowinfo;
        struct util_position offset;

        if (!widget->textcached)
        {

            text_getrowinfo(rowinfo, font, label, length, widget->attributes.wrap, util_max((int)placement->size.w - rowx, 0), icurrent);

            widget->textcached = 1;

        }

        offset.x = text_getrowx(rowinfo, widget->attributes.halign, placement->size.w - padding->w * 2 - rowx) + padding->w + rowx;
        offset.y = text_getrowy(rowinfo, widget->attributes.valign, placement->size.h - padding->h * 2) + padding->h + font->lineheight * num;

        if (util_intersects(line, placement->position.y + offset.y, placement->position.y + offset.y + font->lineheight))
        {

            unsigned int mstart = util_max(0, util_min(widget->markstart, widget->markend) - rowinfo->istart);
            unsigned int mend = util_max(0, util_max(widget->markstart, widget->markend) - rowinfo->istart);

            blit_text(display, font, label + rowinfo->istart, rowinfo->length, placement->position.x + offset.x, placement->position.y + offset.y, line, x0, x2, mstart, mend, color);

        }

    }

}

static void blitsourceicon(struct blit_display *display, char *source, struct util_region *region, int line, int x0, int x2, unsigned int color)
{

    if (cstring_match(source, "critical"))
        blit_iconcritical(display, region, line, x0, x2, color);
    else if (cstring_match(source, "directory"))
        blit_icondirectory(display, region, line, x0, x2, color);
    else if (cstring_match(source, "error"))
        blit_iconerror(display, region, line, x0, x2, color);
    else if (cstring_match(source, "file"))
        blit_iconfile(display, region, line, x0, x2, color);
    else if (cstring_match(source, "info"))
        blit_iconinfo(display, region, line, x0, x2, color);
    else if (cstring_match(source, "power"))
        blit_iconpower(display, region, line, x0, x2, color);
    else if (cstring_match(source, "settings"))
        blit_iconsettings(display, region, line, x0, x2, color);
    else if (cstring_match(source, "warning"))
        blit_iconwarning(display, region, line, x0, x2, color);

}

static void renderbutton(struct blit_display *display, struct widget *widget, int line, int x0, int x2)
{

    struct util_size padding = util_size(CONFIG_BUTTON_PADDING_WIDTH, CONFIG_BUTTON_PADDING_HEIGHT);
    unsigned int shade = getshade(widget);
    unsigned int color = (shade == SHADE_DISABLED) ? cmap_shade(cmap_get(CMAP_TEXTCOLOR), 4) : cmap_tint(cmap_get(CMAP_TEXTCOLOR), 16);

    blitraised(display, &widget->placement, line, x0, x2, cmap_tint(cmap_get(CMAP_BACKGROUND), 2), 8, shade);

    if (widget->attributes.source)
        blitsourceicon(display, strpool_getstring(widget->attributes.source), &widget->placement, line, x0, x2, color);
    else
        textrender(display, widget, &widget->placement, color, x0, x2, 0, &padding, 0, line);

}

static void rendermedia(struct blit_display *display, struct widget *widget, int line, int x0, int x2)
{

    struct pool_rawresource *resource = widget->resource;
    unsigned int palette[WIDGET_PALETTE + 1];
    unsigned int i;

    palette[0] = 0;

    for (i = 0; i < WIDGET_PALETTE; i++)
        palette[i + 1] = (widget->palette[i] < CMAP_COLORS) ? cmap_get(widget->palette[i]) : 0;

    if (resource && resource->data)
        blit_raw(display, resource->data, (widget->attributes.palette) ? palette : 0, WIDGET_PALETTE + 1, widget->attributes.width, widget->attributes.height, line, widget->placement.position.x, widget->placement.position.y, widget->placement.size.w, widget->placement.size.h, x0, x2);

}

static void rendericon(struct blit_display *display, struct widget *widget, int line, int x0, int x2)
{

    unsigned int color = (isindisabled(widget)) ? cmap_shade(cmap_get(CMAP_TEXTCOLOR), 4) : (isinselecteditem(widget)) ? cmap_tint(cmap_get(CMAP_TEXTCOLOR), 16) : cmap_get(CMAP_TEXTCOLOR);

    blitsourceicon(display, strpool_getstring(widget->attributes.source), &widget->placement, line, x0, x2, color);

}

static void renderlayout(struct blit_display *display, struct widget *widget, int line, int x0, int x2)
{

}

static void renderthumb(struct blit_display *display, struct widget *widget, int line, int x0, int x2)
{

    blitraised(display, &widget->thumb, line, x0, x2, cmap_tint(cmap_get(CMAP_BACKGROUND), 2), 8, SHADE_NORMAL);

}

static void renderbox(struct blit_display *display, struct widget *widget, int line, int x0, int x2)
{

    struct util_region cursor = util_region(widget->cursorposition.x, widget->cursorposition.y, widget->cursorsize.w, widget->cursorsize.h);
    struct util_region inside = util_region(widget->placement.position.x + CONFIG_FRAME_WIDTH, widget->cclip.position.y, util_max((int)widget->placement.size.w - CONFIG_FRAME_WIDTH * 2, 0), widget->cclip.size.h);
    struct util_region rcursor = util_region_intersection(&cursor, &inside);
    unsigned int shade = getshade(widget);

    if (widget->attributes.mode != ATTR_MODE_EDIT && shade != SHADE_DISABLED)
        shade = SHADE_NORMAL;

    blitsunken(display, &widget->placement, line, x0, x2, getframecolor(shade));
    blithoverframe(display, &widget->placement, line, x0, x2, shade);

    if ((isfocused(widget) && widget->attributes.mode == ATTR_MODE_EDIT) || (widget->appcursor && isinfocusedwindow(widget)))
        blit_iconcursor(display, &rcursor, line, x0, x2, cmap_get(CMAP_TEXTCOLOR));

}

static void renderpanel(struct blit_display *display, struct widget *widget, int line, int x0, int x2)
{

    blit_frame(display, &widget->placement, line, x0, x2, cmap_get(CMAP_FRAME), cmap_shade(cmap_get(CMAP_BACKGROUND), 2), cmap_get(CMAP_BACKGROUND));

}

struct util_region render_getcyclearrow(struct widget *widget, unsigned int forward)
{

    int width = CONFIG_BUTTON_PADDING_WIDTH * 2 + CONFIG_SELECT_ARROW_WIDTH;
    int x = (forward) ? widget->placement.position.x + (int)widget->placement.size.w - width : widget->placement.position.x;

    return util_region(x, widget->placement.position.y, width, widget->placement.size.h);

}

static void rendercycle(struct blit_display *display, struct widget *widget, int line, int x0, int x2)
{

    struct util_region rprev = render_getcyclearrow(widget, 0);
    struct util_region rnext = render_getcyclearrow(widget, 1);
    struct util_size padding = util_size(rprev.size.w, CONFIG_BUTTON_PADDING_HEIGHT);
    unsigned int shade = getshade(widget);
    unsigned int text = gettextcolor(shade);
    int textx0 = util_max(x0, rprev.position.x + (int)rprev.size.w);
    int textx2 = util_min(x2, rnext.position.x);

    blitsunken(display, &widget->placement, line, x0, x2, getframecolor(shade));
    blithoverframe(display, &widget->placement, line, x0, x2, shade);
    blit_iconarrowleft(display, &rprev, line, x0, x2, text);
    blit_iconarrowright(display, &rnext, line, x0, x2, text);

    if (textx2 > textx0)
        textrender(display, widget, &widget->placement, text, textx0, textx2, 0, &padding, 0, line);

}

static void renderselect(struct blit_display *display, struct widget *widget, int line, int x0, int x2)
{

    struct util_size padding = util_size(CONFIG_BUTTON_PADDING_WIDTH, CONFIG_BUTTON_PADDING_HEIGHT);
    int right = widget->placement.position.x + (int)widget->placement.size.w - (int)padding.w;
    struct util_region rarrow = util_region(right - CONFIG_SELECT_ARROW_WIDTH, widget->placement.position.y, CONFIG_SELECT_ARROW_WIDTH, widget->placement.size.h);
    unsigned int shade = getshade(widget);
    unsigned int text = gettextcolor(shade);
    int textx2 = util_min(x2, right - (int)padding.w - CONFIG_SELECT_ARROW_WIDTH);

    if (shade == SHADE_FOCUS)
        blitraised(display, &widget->placement, line, x0, x2, cmap_get(CMAP_ACCENT), 16, SHADE_NORMAL);
    else
        blitsunken(display, &widget->placement, line, x0, x2, getframecolor(shade));

    blithoverframe(display, &widget->placement, line, x0, x2, shade);
    blit_iconarrowdown(display, &rarrow, line, x0, x2, text);

    if (textx2 > x0)
        textrender(display, widget, &widget->placement, text, x0, textx2, 0, &padding, 0, line);

}

static void rendertext(struct blit_display *display, struct widget *widget, int line, int x0, int x2)
{

    struct text_font *font = pool_getfont(widget->attributes.weight);
    int top = 0;

    if (widget->attributes.valign != ATTR_VALIGN_TOP)
    {

        if (!widget->texttopcached)
        {

            struct text_rowinfo rowinfo;

            widget->texttop = 0;

            if (text_getrowinfo(&rowinfo, font, strpool_getstring(widget->attributes.label), strpool_getcstringlength(widget->attributes.label), widget->attributes.wrap, widget->placement.size.w - widget->rowstart.x, 0))
                widget->texttop = text_getrowy(&rowinfo, widget->attributes.valign, widget->placement.size.h);

            widget->texttopcached = 1;

        }

        top = widget->texttop;

    }

    if (line >= widget->placement.position.y + top)
    {

        unsigned int text = (isindisabled(widget)) ? cmap_shade(cmap_get(CMAP_TEXTCOLOR), 4) : (isinselecteditem(widget)) ? cmap_tint(cmap_get(CMAP_TEXTCOLOR), 16) : cmap_get(CMAP_TEXTCOLOR);
        unsigned int rownum = (line - widget->placement.position.y - top) / font->lineheight;

        textrender(display, widget, &widget->placement, text, x0, x2, widget->rowstart.x, &zerosize, rownum, line);

    }

}

static void tintline(struct blit_display *display, unsigned int count, int x0, int x2)
{

    unsigned int i;

    for (i = 0; i < count; i++)
        blit_tintline(display, cmap_get(CMAP_TINT), x0, x2);

}

static void renderitem(struct blit_display *display, struct widget *widget, int line, int x0, int x2)
{

    unsigned int shade = getshade(widget);

    if (widget->selected)
        blit_alphaline(display, cmap_get(CMAP_ACCENT), x0, x2);
    else if (shade == SHADE_HOVER)
        tintline(display, 1, x0, x2);
    else if (shade == SHADE_FOCUS)
        tintline(display, 4, x0, x2);

}

static struct util_size measurewindow(struct widget *widget, struct util_size *limit, unsigned int minimum)
{

    struct util_size inner = util_size_sub(limit, 0, CONFIG_WINDOW_BUTTON_HEIGHT);
    struct text_info title = text_info(pool_getfont(ATTR_WEIGHT_NORMAL), strpool_getstring(widget->attributes.label), strpool_getcstringlength(widget->attributes.label), ATTR_WRAP_NONE, limit->w, 0);
    struct util_size csize;

    measurespans = 1;
    measureminimum = minimum;
    csize = childrengetsize(widget, &inner);
    measurespans = 0;
    measureminimum = 0;

    if (!minimum)
        csize.w = util_max(csize.w, title.width + CONFIG_WINDOW_BUTTON_WIDTH * 4);

    return util_size(util_clamp(csize.w, CONFIG_WINDOW_BUTTON_WIDTH * 4, limit->w), util_clamp(csize.h + CONFIG_WINDOW_BUTTON_HEIGHT, 0, limit->h));

}

struct util_size render_getwindowsize(struct widget *widget, struct util_size *limit)
{

    return measurewindow(widget, limit, 0);

}

struct util_size render_getwindowminsize(struct widget *widget, struct util_size *limit)
{

    return measurewindow(widget, limit, 1);

}

struct util_region render_getwindowbutton(struct widget *widget, unsigned int button)
{

    unsigned int menu = (widget->settings) ? CONFIG_WINDOW_BUTTON_WIDTH : 0;

    switch (button)
    {

    case RENDER_WINDOWBUTTON_MAXIMIZE:
        return util_region(widget->placement.position.x, widget->placement.position.y, CONFIG_WINDOW_BUTTON_WIDTH, CONFIG_WINDOW_BUTTON_HEIGHT);

    case RENDER_WINDOWBUTTON_MENU:
        return util_region(widget->placement.position.x + widget->placement.size.w - CONFIG_WINDOW_BUTTON_WIDTH - menu, widget->placement.position.y, menu, CONFIG_WINDOW_BUTTON_HEIGHT);

    case RENDER_WINDOWBUTTON_CLOSE:
        return util_region(widget->placement.position.x + widget->placement.size.w - CONFIG_WINDOW_BUTTON_WIDTH, widget->placement.position.y, CONFIG_WINDOW_BUTTON_WIDTH, CONFIG_WINDOW_BUTTON_HEIGHT);

    }

    return util_region(widget->placement.position.x + CONFIG_WINDOW_BUTTON_WIDTH, widget->placement.position.y, widget->placement.size.w - CONFIG_WINDOW_BUTTON_WIDTH * 2 - menu, CONFIG_WINDOW_BUTTON_HEIGHT);

}

static void renderwindow(struct blit_display *display, struct widget *widget, int line, int x0, int x2)
{

    struct util_region rmaximize = render_getwindowbutton(widget, RENDER_WINDOWBUTTON_MAXIMIZE);
    struct util_region rtitle = render_getwindowbutton(widget, RENDER_WINDOWBUTTON_TITLE);
    struct util_region rhamburger = render_getwindowbutton(widget, RENDER_WINDOWBUTTON_MENU);
    struct util_region rclose = render_getwindowbutton(widget, RENDER_WINDOWBUTTON_CLOSE);
    unsigned int onmaximize = util_region_intersects(&rmaximize, mouse.x, mouse.y);
    unsigned int onhamburger = util_region_intersects(&rhamburger, mouse.x, mouse.y);
    unsigned int onclose = util_region_intersects(&rclose, mouse.x, mouse.y);
    unsigned int focused = widget == focusedwindow;
    unsigned int base = (focused) ? cmap_get(CMAP_ACCENT) : cmap_tint(cmap_get(CMAP_BACKGROUND), 2);
    unsigned int lift = (focused) ? 16 : 8;
    unsigned int normal = cmap_get(CMAP_TEXTCOLOR);
    unsigned int hover = cmap_tint(cmap_get(CMAP_TEXTCOLOR), 16);
    int tx0 = util_max(x0, rtitle.position.x);
    int tx2 = util_min(x2, rtitle.position.x + (int)rtitle.size.w);

    blitraised(display, &rmaximize, line, x0, x2, base, lift, SHADE_NORMAL);
    blitraised(display, &rtitle, line, x0, x2, base, lift, SHADE_NORMAL);
    blitraised(display, &rclose, line, x0, x2, base, lift, SHADE_NORMAL);

    if (widget->settings)
        blitraised(display, &rhamburger, line, x0, x2, base, lift, SHADE_NORMAL);

    if (tx0 < tx2)
        textrender(display, widget, &rtitle, hover, tx0, tx2, 0, &zerosize, 0, line);

    blit_iconmaximize(display, &rmaximize, line, x0, x2, (onmaximize) ? hover : normal);
    blit_iconx(display, &rclose, line, x0, x2, (onclose) ? hover : normal);

    if (widget->settings)
        blit_iconhamburger(display, &rhamburger, line, x0, x2, (onhamburger) ? hover : normal);

}

static void damagemouse(void)
{

    struct util_region region = blit_getmouseregion(mousetype, mouse.x, mouse.y);

    render_damage(region.position.x, region.position.y, region.position.x + region.size.w, region.position.y + region.size.h);

}

void render_setmouse(int x, int y, unsigned int type)
{

    if (x != mouse.x || y != mouse.y || type != mousetype)
    {

        struct list_item *current = 0;

        while ((current = pool_next(current)))
        {

            struct widget *widget = current->data;
            unsigned int button;

            if (widget->type != WIDGET_TYPE_WINDOW)
                continue;

            for (button = RENDER_WINDOWBUTTON_MAXIMIZE; button <= RENDER_WINDOWBUTTON_CLOSE; button++)
            {

                struct util_region region = render_getwindowbutton(widget, button);

                if (util_region_intersects(&region, mouse.x, mouse.y) != util_region_intersects(&region, x, y))
                    render_damage(region.position.x, region.position.y, region.position.x + region.size.w, region.position.y + region.size.h);

            }

        }

        damagemouse();

        mouse.x = x;
        mouse.y = y;
        mousetype = type;

        damagemouse();

    }

}

void render_setstate(struct widget *hover, struct widget *focus, struct widget *window)
{

    hoverwidget = hover;
    focusedwidget = focus;
    focusedwindow = window;

}

void render_place(struct widget *widget, struct util_region *placement, struct util_region *clip)
{

    place(widget, placement, clip);

}

void render_damage(int x0, int y0, int x2, int y2)
{

    if (hasdamage)
    {

        area.position0.x = util_min(x0, area.position0.x);
        area.position0.y = util_min(y0, area.position0.y);
        area.position2.x = util_max(x2, area.position2.x);
        area.position2.y = util_max(y2, area.position2.y);

    }

    else
    {

        area.position0.x = x0;
        area.position0.y = y0;
        area.position2.x = x2;
        area.position2.y = y2;

    }

    hasdamage = 1;

}

void render_undamage(void)
{

    hasdamage = 0;

}

struct util_region render_update(struct blit_display *display)
{

    static struct damaged damaged[POOL_WIDGETS];
    struct list_item *current = 0;
    unsigned int ndamaged = 0;
    struct area clipped;
    int line;

    if (hasdamage)
    {

        clipped.position0.x = util_clamp(area.position0.x, display->region.position.x, display->region.position.x + (int)display->region.size.w);
        clipped.position0.y = util_clamp(area.position0.y, display->region.position.y, display->region.position.y + (int)display->region.size.h);
        clipped.position2.x = util_clamp(area.position2.x, display->region.position.x, display->region.position.x + (int)display->region.size.w);
        clipped.position2.y = util_clamp(area.position2.y, display->region.position.y, display->region.position.y + (int)display->region.size.h);

        if (clipped.position0.x < clipped.position2.x && clipped.position0.y < clipped.position2.y)
        {

            while ((current = pool_next(current)) && ndamaged < POOL_WIDGETS)
            {

                struct widget *widget = current->data;
                struct util_region visible = util_region_intersection(&widget->placement, &widget->clip);

                if (visible.position.x < clipped.position2.x && visible.position.x + (int)visible.size.w > clipped.position0.x)
                {

                    if (visible.position.y < clipped.position2.y && visible.position.y + (int)visible.size.h > clipped.position0.y)
                    {

                        struct damaged *entry = &damaged[ndamaged++];

                        entry->widget = widget;
                        entry->scrollbar = widget_hasscrollbar(widget);
                        entry->x0 = util_max(visible.position.x, clipped.position0.x);
                        entry->x2 = util_min(visible.position.x + visible.size.w, clipped.position2.x);
                        entry->y0 = visible.position.y;
                        entry->y2 = visible.position.y + visible.size.h;

                    }

                }

            }

            for (line = clipped.position0.y; line < clipped.position2.y; line++)
            {

                unsigned int i;

                for (i = 0; i < ndamaged; i++)
                {

                    struct damaged *entry = &damaged[i];

                    if (line >= entry->y0 && line < entry->y2)
                    {

                        calls[entry->widget->type].render(display, entry->widget, line, entry->x0, entry->x2);

                        if (entry->scrollbar)
                            renderthumb(display, entry->widget, line, entry->x0, entry->x2);

                    }

                }

                blit_mouse(display, mousetype, mouse.x, mouse.y, line, clipped.position0.x, clipped.position2.x);
                blit(display, line, clipped.position0.x, clipped.position2.x);

            }

        }

        else
        {

            return util_region(0, 0, 0, 0);

        }

    }

    else
    {

        return util_region(0, 0, 0, 0);

    }

    return util_region(clipped.position0.x - display->region.position.x, clipped.position0.y - display->region.position.y, clipped.position2.x - clipped.position0.x, clipped.position2.y - clipped.position0.y);

}

static void setupcall(unsigned int type, struct util_size (*getsize)(struct widget *widget, struct util_size *limit, struct util_position *rowstart), void (*place)(struct widget *widget), void (*render)(struct blit_display *display, struct widget *widget, int line, int x0, int x2))
{

    struct calls *call = &calls[type];

    call->getsize = getsize;
    call->place = place;
    call->render = render;

}

unsigned int render_unit(unsigned int count)
{

    return count * unit;

}

void render_setunit(unsigned int size)
{

    unit = size;

}

void render_init(void)
{

    render_setunit(CONFIG_UNIT);

    setupcall(WIDGET_TYPE_BOX, getsizebox, placebox, renderbox);
    setupcall(WIDGET_TYPE_BUTTON, getsizebutton, 0, renderbutton);
    setupcall(WIDGET_TYPE_CYCLE, getsizecycle, 0, rendercycle);
    setupcall(WIDGET_TYPE_ICON, getsizeicon, 0, rendericon);
    setupcall(WIDGET_TYPE_ITEM, getsizechildren, 0, renderitem);
    setupcall(WIDGET_TYPE_EACH, getsizeeach, 0, renderlayout);
    setupcall(WIDGET_TYPE_LAYOUT, getsizechildren, 0, renderlayout);
    setupcall(WIDGET_TYPE_MEDIA, getsizemedia, 0, rendermedia);
    setupcall(WIDGET_TYPE_PANEL, getsizepanel, placepanel, renderpanel);
    setupcall(WIDGET_TYPE_SELECT, getsizeselect, placeselect, renderselect);
    setupcall(WIDGET_TYPE_TEXT, textsize, 0, rendertext);
    setupcall(WIDGET_TYPE_WINDOW, getsizefixed, placewindow, renderwindow);

}

