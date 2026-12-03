#include <fudge.h>
#include <hash.h>
#include "util.h"
#include "text.h"
#include "attr.h"
#include "widget.h"
#include "strpool.h"

#define WIDGET_COPYSIZE                 4096

void widget_setattribute(struct widget *widget, unsigned int attribute, char *value)
{

    switch (attribute)
    {

    case ATTR_CHECKED:
        widget->attributes.checked = attr_update(ATTR_CHECKED, value, widget->attributes.checked);

        break;

    case ATTR_COLOR:
        widget->attributes.color = attr_update(ATTR_COLOR, value, widget->attributes.color);

        break;

    case ATTR_DATA:
        widget->attributes.data = attr_update(ATTR_DATA, value, widget->attributes.data);

        break;

    case ATTR_DISPLAY:
        widget->attributes.display = attr_update(ATTR_DISPLAY, value, widget->attributes.display);

        break;

    case ATTR_EXTENT:
        widget->attributes.extent = attr_update(ATTR_EXTENT, value, widget->attributes.extent);

        break;

    case ATTR_FLOW:
        widget->attributes.flow = attr_update(ATTR_FLOW, value, widget->attributes.flow);

        break;

    case ATTR_HEIGHT:
        widget->attributes.height = attr_update(ATTR_HEIGHT, value, widget->attributes.height);

        break;

    case ATTR_HALIGN:
        widget->attributes.halign = attr_update(ATTR_HALIGN, value, widget->attributes.halign);

        break;

    case ATTR_ID:
        widget->attributes.id = attr_update(ATTR_ID, value, widget->attributes.id);
        widget->idhash = djb_hash(strpool_getcstringlength(widget->attributes.id), strpool_getstring(widget->attributes.id));

        break;

    case ATTR_IN:
        widget->attributes.in = attr_update(ATTR_IN, value, widget->attributes.in);

        break;

    case ATTR_LABEL:
        widget->attributes.label = attr_update(ATTR_LABEL, value, widget->attributes.label);

        break;

    case ATTR_MIMETYPE:
        widget->attributes.mimetype = attr_update(ATTR_MIMETYPE, value, widget->attributes.mimetype);

        break;

    case ATTR_MODE:
        widget->attributes.mode = attr_update(ATTR_MODE, value, widget->attributes.mode);

        break;

    case ATTR_ONCHANGE:
        widget->attributes.onchange = attr_update(ATTR_ONCHANGE, value, widget->attributes.onchange);

        break;

    case ATTR_ONCLICK:
        widget->attributes.onclick = attr_update(ATTR_ONCLICK, value, widget->attributes.onclick);

        break;

    case ATTR_ONCLOSE:
        widget->attributes.onclose = attr_update(ATTR_ONCLOSE, value, widget->attributes.onclose);

        break;

    case ATTR_ONENTER:
        widget->attributes.onenter = attr_update(ATTR_ONENTER, value, widget->attributes.onenter);

        break;

    case ATTR_ONRESIZE:
        widget->attributes.onresize = attr_update(ATTR_ONRESIZE, value, widget->attributes.onresize);

        break;

    case ATTR_ONSCROLL:
        widget->attributes.onscroll = attr_update(ATTR_ONSCROLL, value, widget->attributes.onscroll);

        break;

    /* the owner moved its content itself, so the position is not reported back to it */
    case ATTR_SCROLL:
        widget->scroll.y = attr_update(ATTR_SCROLL, value, 0);
        widget->reportedscroll = widget->scroll.y;

        break;

    case ATTR_ONSELECT:
        widget->attributes.onselect = attr_update(ATTR_ONSELECT, value, widget->attributes.onselect);

        break;

    case ATTR_OVERFLOW:
        widget->attributes.overflow = attr_update(ATTR_OVERFLOW, value, widget->attributes.overflow);

        break;

    case ATTR_PADDING:
        widget->attributes.padding = attr_update(ATTR_PADDING, value, widget->attributes.padding);

        break;

    case ATTR_SOURCE:
        widget->attributes.source = attr_update(ATTR_SOURCE, value, widget->attributes.source);

        break;

    case ATTR_SPACING:
        widget->attributes.spacing = attr_update(ATTR_SPACING, value, widget->attributes.spacing);

        break;

    case ATTR_SPAN:
        widget->attributes.span = attr_update(ATTR_SPAN, value, widget->attributes.span);

        break;

    case ATTR_VALIGN:
        widget->attributes.valign = attr_update(ATTR_VALIGN, value, widget->attributes.valign);

        break;

    case ATTR_WIDTH:
        widget->attributes.width = attr_update(ATTR_WIDTH, value, widget->attributes.width);

        break;

    case ATTR_WEIGHT:
        widget->attributes.weight = attr_update(ATTR_WEIGHT, value, widget->attributes.weight);

        break;

    case ATTR_WRAP:
        widget->attributes.wrap = attr_update(ATTR_WRAP, value, widget->attributes.wrap);

        break;

    }

}

void widget_unsetattributes(struct widget *widget)
{

    widget_setattribute(widget, ATTR_CHECKED, 0);
    widget_setattribute(widget, ATTR_COLOR, 0);
    widget_setattribute(widget, ATTR_DATA, 0);
    widget_setattribute(widget, ATTR_DISPLAY, 0);
    widget_setattribute(widget, ATTR_EXTENT, 0);
    widget_setattribute(widget, ATTR_FLOW, 0);
    widget_setattribute(widget, ATTR_HALIGN, 0);
    widget_setattribute(widget, ATTR_HEIGHT, 0);
    widget_setattribute(widget, ATTR_ID, 0);
    widget_setattribute(widget, ATTR_IN, 0);
    widget_setattribute(widget, ATTR_LABEL, 0);
    widget_setattribute(widget, ATTR_MIMETYPE, 0);
    widget_setattribute(widget, ATTR_MODE, 0);
    widget_setattribute(widget, ATTR_ONCHANGE, 0);
    widget_setattribute(widget, ATTR_ONCLICK, 0);
    widget_setattribute(widget, ATTR_ONCLOSE, 0);
    widget_setattribute(widget, ATTR_ONENTER, 0);
    widget_setattribute(widget, ATTR_ONRESIZE, 0);
    widget_setattribute(widget, ATTR_ONSCROLL, 0);
    widget_setattribute(widget, ATTR_ONSELECT, 0);
    widget_setattribute(widget, ATTR_OVERFLOW, 0);
    widget_setattribute(widget, ATTR_PADDING, 0);
    widget_setattribute(widget, ATTR_SOURCE, 0);
    widget_setattribute(widget, ATTR_SPACING, 0);
    widget_setattribute(widget, ATTR_SPAN, 0);
    widget_setattribute(widget, ATTR_VALIGN, 0);
    widget_setattribute(widget, ATTR_WEIGHT, 0);
    widget_setattribute(widget, ATTR_WIDTH, 0);
    widget_setattribute(widget, ATTR_WRAP, 0);

}

unsigned int widget_intersectsy(struct widget *widget, int y)
{

    return util_region_intersectsy(&widget->placement, y) && util_region_intersectsy(&widget->clip, y);

}

unsigned int widget_intersects(struct widget *widget, int x, int y)
{

    return util_region_intersects(&widget->placement, x, y) && util_region_intersects(&widget->clip, x, y);

}

unsigned int widget_isdragable(struct widget *widget)
{

    switch (widget->type)
    {

    case WIDGET_TYPE_WINDOW:
        return 1;

    }

    return 0;

}

unsigned int widget_isresizable(struct widget *widget)
{

    switch (widget->type)
    {

    case WIDGET_TYPE_WINDOW:
        return 1;

    }

    return 0;

}

unsigned int widget_islink(struct widget *widget)
{

    return widget->type == WIDGET_TYPE_TEXT && widget->attributes.mode == ATTR_MODE_LINK;

}

unsigned int widget_isinteractive(struct widget *widget)
{

    if (widget->attributes.mode == ATTR_MODE_DISABLED)
        return 0;

    switch (widget->type)
    {

    case WIDGET_TYPE_TEXT:
        return widget_islink(widget);

    case WIDGET_TYPE_ICON:
        return widget->attributes.onclick != 0;

    case WIDGET_TYPE_BUTTON:
    case WIDGET_TYPE_CYCLE:
    case WIDGET_TYPE_BOX:
    case WIDGET_TYPE_SELECT:
    case WIDGET_TYPE_TAB:
    case WIDGET_TYPE_ITEM:
    case WIDGET_TYPE_WINDOW:
        return 1;

    }

    return 0;

}

unsigned int widget_istemplate(struct widget *widget)
{

    return widget->parent && widget->parent->type == WIDGET_TYPE_EACH && !widget->instance && !widget->destroyed;

}

unsigned int widget_iscopyof(struct widget *widget, char *key)
{

    return widget->instance && !widget->destroyed && cstring_match(strpool_getstring(widget->instance), key);

}

char *widget_getdata(struct widget *widget)
{

    return strpool_getstring(widget->attributes.data);

}

unsigned int widget_isshown(struct widget *widget)
{

    return widget->attributes.display != ATTR_DISPLAY_NONE && !widget_istemplate(widget);

}

unsigned int widget_ishidden(struct widget *widget)
{

    while (widget && widget_isshown(widget))
        widget = widget->parent;

    return widget != 0;

}

static void copyattribute(struct widget *widget, unsigned int attribute, unsigned int index)
{

    static char buffer[WIDGET_COPYSIZE];
    unsigned int length = strpool_getcstringlength(index);

    if (length >= WIDGET_COPYSIZE)
        length = WIDGET_COPYSIZE - 1;

    buffer_write(buffer, WIDGET_COPYSIZE, strpool_getstring(index), length, 0);

    buffer[length] = '\0';

    widget_setattribute(widget, attribute, (index) ? buffer : 0);

}

void widget_copyattributes(struct widget *widget, struct widget *from)
{

    widget->attributes.checked = from->attributes.checked;
    widget->attributes.color = from->attributes.color;
    widget->attributes.display = from->attributes.display;
    widget->attributes.extent = from->attributes.extent;
    widget->attributes.flow = from->attributes.flow;
    widget->attributes.halign = from->attributes.halign;
    widget->attributes.height = from->attributes.height;
    widget->attributes.mimetype = from->attributes.mimetype;
    widget->attributes.mode = from->attributes.mode;
    widget->attributes.overflow = from->attributes.overflow;
    widget->attributes.padding = from->attributes.padding;
    widget->attributes.spacing = from->attributes.spacing;
    widget->attributes.span = from->attributes.span;
    widget->attributes.valign = from->attributes.valign;
    widget->attributes.weight = from->attributes.weight;
    widget->attributes.width = from->attributes.width;
    widget->attributes.wrap = from->attributes.wrap;

    copyattribute(widget, ATTR_DATA, from->attributes.data);
    copyattribute(widget, ATTR_LABEL, from->attributes.label);
    copyattribute(widget, ATTR_ONCHANGE, from->attributes.onchange);
    copyattribute(widget, ATTR_ONCLICK, from->attributes.onclick);
    copyattribute(widget, ATTR_ONCLOSE, from->attributes.onclose);
    copyattribute(widget, ATTR_ONENTER, from->attributes.onenter);
    copyattribute(widget, ATTR_ONRESIZE, from->attributes.onresize);
    copyattribute(widget, ATTR_ONSCROLL, from->attributes.onscroll);
    copyattribute(widget, ATTR_ONSELECT, from->attributes.onselect);
    copyattribute(widget, ATTR_SOURCE, from->attributes.source);

}

unsigned int widget_iseditable(struct widget *widget)
{

    return widget->type == WIDGET_TYPE_BOX && widget->attributes.mode == ATTR_MODE_EDIT;

}

static unsigned int isinselect(struct widget *widget)
{

    return widget->parent && widget->parent->source == widget->source && widget->parent->type == WIDGET_TYPE_SELECT;

}

unsigned int widget_isscrollable(struct widget *widget)
{

    return widget->attributes.overflow == ATTR_OVERFLOW_SCROLL || isinselect(widget);

}

unsigned int widget_hasscrollbar(struct widget *widget)
{

    return widget->attributes.overflow == ATTR_OVERFLOW_SCROLL && !isinselect(widget);

}

struct util_region widget_getview(struct widget *widget)
{

    int x = widget->cplacement.position.x + widget->scroll.x;
    int y = widget->cplacement.position.y + ((widget->attributes.extent) ? 0 : widget->scroll.y);
    int top = y - widget->placement.position.y;

    return util_region(x, y, widget->cplacement.size.w, util_max((int)widget->placement.size.h - top * 2, 0));

}

void widget_scrollto(struct widget *widget, struct util_region *region)
{

    struct util_region view = widget_getview(widget);
    int right = (region->position.x + (int)region->size.w) - (view.position.x + (int)view.size.w);
    int bottom = (region->position.y + (int)region->size.h) - (view.position.y + (int)view.size.h);

    if (region->position.x < view.position.x)
        widget->scroll.x -= view.position.x - region->position.x;
    else if (right > 0)
        widget->scroll.x += right;

    if (region->position.y < view.position.y)
        widget->scroll.y -= view.position.y - region->position.y;
    else if (bottom > 0)
        widget->scroll.y += bottom;

}

void widget_init_attributes(struct widget_attributes *attributes, unsigned type)
{

    attributes->checked = 0;
    attributes->color = 0;
    attributes->data = 0;
    attributes->display = ATTR_DISPLAY_BLOCK;
    attributes->extent = 0;
    attributes->flow = ATTR_FLOW_DEFAULT;
    attributes->halign = ATTR_HALIGN_LEFT;
    attributes->height = 0;
    attributes->id = 0;
    attributes->in = 0;
    attributes->label = 0;
    attributes->mimetype = ATTR_MIMETYPE_NONE;
    attributes->mode = ATTR_MODE_NORMAL;
    attributes->onchange = 0;
    attributes->onclick = 0;
    attributes->onclose = 0;
    attributes->onenter = 0;
    attributes->onresize = 0;
    attributes->onscroll = 0;
    attributes->onselect = 0;
    attributes->overflow = ATTR_OVERFLOW_NONE;
    attributes->padding = 0;
    attributes->source = 0;
    attributes->spacing = 0;
    attributes->span = 0;
    attributes->valign = ATTR_VALIGN_TOP;
    attributes->weight = ATTR_WEIGHT_NORMAL;
    attributes->width = 0;
    attributes->wrap = ATTR_WRAP_NONE;

    switch (type)
    {

    case WIDGET_TYPE_BUTTON:
        attributes->halign = ATTR_HALIGN_CENTER;
        attributes->valign = ATTR_VALIGN_MIDDLE;
        attributes->weight = ATTR_WEIGHT_BOLD;

        break;

    case WIDGET_TYPE_CYCLE:
        attributes->halign = ATTR_HALIGN_CENTER;
        attributes->valign = ATTR_VALIGN_MIDDLE;

        break;

    case WIDGET_TYPE_SELECT:
        attributes->valign = ATTR_VALIGN_MIDDLE;

        break;

    case WIDGET_TYPE_ITEM:
    case WIDGET_TYPE_TAB:
        attributes->flow = ATTR_FLOW_HORIZONTALSTRETCH;

        break;

    case WIDGET_TYPE_WINDOW:
        attributes->flow = ATTR_FLOW_STRETCH;
        attributes->halign = ATTR_HALIGN_CENTER;
        attributes->valign = ATTR_VALIGN_MIDDLE;
        attributes->weight = ATTR_WEIGHT_BOLD;

        break;

    }

}

void widget_init(struct widget *widget, unsigned int source, unsigned int type)
{

    widget->source = source;
    widget->type = type;
    widget->destroyed = 0;
    widget->raw = 0;
    widget->instance = 0;
    widget->settings = 0;
    widget->rowfirst = 0;
    widget->rowcount = 0;
    widget->rowstride = 0;
    widget->rebind = 0;
    widget->parent = 0;
    widget->markstart = 0;
    widget->markend = 0;
    widget->cursor = 0;
    widget->followcursor = 0;
    widget->sticky = 0;
    widget->stickyindex = 0;
    widget->stickyx = 0;
    widget->resource = 0;
    widget->appcursor = 0;
    widget->columns = 0;
    widget->rows = 0;
    widget->viewwidth = 0;
    widget->viewheight = 0;
    widget->selected = 0;
    widget->anchor = 0;
    widget->textrow = 0;
    widget->textoffset = 0;
    widget->serial = 0;
    widget->scrollmax = 0;
    widget->position = util_position(0, 0);
    widget->size = util_size(0, 0);
    widget->scroll = util_position(0, 0);
    widget->reportedscroll = 0;
    widget->cursorposition = util_position(0, 0);
    widget->cursorsize = util_size(0, 0);
    widget->placement = util_region(0, 0, 0, 0);
    widget->cplacement = util_region(0, 0, 0, 0);
    widget->clip = util_region(0, 0, 0, 0);
    widget->cclip = util_region(0, 0, 0, 0);
    widget->rowstart = util_position(0, 0);
    widget->rowstop = util_position(0, 0);

    widget_init_attributes(&widget->attributes, widget->type);

}

