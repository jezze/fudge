#include <fudge.h>
#include <abi.h>
#include "util.h"
#include "text.h"
#include "attr.h"
#include "widget.h"
#include "pool.h"
#include "cmap.h"
#include "blit.h"

#define REL0                            1
#define REL1                            2
#define REL2                            3
#define FRAME_SHADOW                    0
#define FRAME_BODY                      1
#define FRAME_INSET                     2
#define FRAME_LINE                      3
#define FRAME_COLORS                    4
#define FRAME_LINE0                     1
#define FRAME_LINE1                     3
#define FRAME_LINE2                     5
#define FRAME_LINE3                     7
#define FRAME_ROWS                      7

struct linesegment
{

    unsigned int t0;
    unsigned int t1;
    int p0;
    int p1;
    unsigned int color;

};

struct rowsegment
{

    unsigned int t0;
    unsigned int t1;
    int p0;
    int p1;
    struct linesegment *lines;
    unsigned int numlines;

};

struct mouse
{

    struct blit_image image;
    int hotx;
    int hoty;

};

static struct mouse mice[BLIT_MOUSES];
static struct blit_image icons[BLIT_ICONS];

static int getpoint(unsigned int type, int p, int o, int m)
{

    switch (type)
    {

    case REL0:
        return o + p;

    case REL1:
        return o + p + m / 2;

    case REL2:
        return o + p + m;

    }

    return p;

}

static struct rowsegment *findrowsegment(struct rowsegment *rows, unsigned int length, int line, int y, int h)
{

    unsigned int i;

    for (i = 0; i < length; i++)
    {

        struct rowsegment *current = &rows[i];

        if (util_intersects(line, getpoint(current->t0, current->p0, y, h), getpoint(current->t1, current->p1, y, h)))
            return current;

    }

    return 0;

}

static void blitsegment(struct blit_display *display, struct rowsegment *rows, unsigned int count, unsigned int line, struct util_region *region, int x0, int x2, unsigned int *colors)
{

    struct rowsegment *rs = findrowsegment(rows, count, line, region->position.y, region->size.h);

    if (rs)
    {

        unsigned int i;

        for (i = 0; i < rs->numlines; i++)
        {

            struct linesegment *current = &rs->lines[i];

            blit_alphaline(display, colors[current->color], util_max(getpoint(current->t0, current->p0, region->position.x, region->size.w), x0), util_min(getpoint(current->t1, current->p1, region->position.x, region->size.w), x2));

        }

    }

}

static void blendline(struct blit_display *display, unsigned int color, int x0, int x2)
{

    unsigned int a = color >> 24;

    if (a == 0xFF)
    {

        blit_line(display, color, x0, x2);

    }

    else if (a)
    {

        unsigned int alpha = a + 1;
        unsigned int ialpha = 256 - a;
        unsigned int r = alpha * ((color >> 16) & 0xFF);
        unsigned int g = alpha * ((color >> 8) & 0xFF);
        unsigned int b = alpha * (color & 0xFF);
        int x;

        for (x = x0; x < x2; x++)
        {

            unsigned int bg = display->linebuffer[x - display->region.position.x];

            display->linebuffer[x - display->region.position.x] = 0xFF000000 | (((r + ialpha * ((bg >> 16) & 0xFF)) >> 8) << 16) | (((g + ialpha * ((bg >> 8) & 0xFF)) >> 8) << 8) | ((b + ialpha * (bg & 0xFF)) >> 8);

        }

    }

}

static void blitimage(struct blit_display *display, struct blit_image *image, int bx, int by, int line, int x0, int x2, unsigned int color)
{

    if (image->pixels && line >= by && line < by + (int)image->height)
    {

        unsigned int *row = image->pixels + (line - by) * image->width;
        int start = util_max(bx, x0);
        int end = util_min(bx + (int)image->width, x2);

        while (start < end)
        {

            unsigned int pixel = row[start - bx];
            int x;

            for (x = start + 1; x < end && row[x - bx] == pixel; x++);

            if (color)
                blit_alphaline(display, (((pixel >> 24) * (color >> 24) / 0xFF) << 24) | (color & 0xFFFFFF), start, x);
            else
                blendline(display, pixel, start, x);

            start = x;

        }

    }

}

static void bliticon(struct blit_display *display, struct blit_image *image, struct util_region *region, int line, int x0, int x2, unsigned int color)
{

    blitimage(display, image, region->position.x + (int)(region->size.w / 2) - (int)(image->width / 2), region->position.y + (int)(region->size.h / 2) - (int)(image->height / 2), line, x0, x2, color);

}

void blit_line(struct blit_display *display, unsigned int color, int x0, int x2)
{

    int x;

    for (x = x0; x < x2; x++)
        display->linebuffer[x - display->region.position.x] = color;

}

void blit_alphaline(struct blit_display *display, unsigned int color, int x0, int x2)
{

    if (display->opaque && (color >> 24))
        blit_line(display, 0xFF000000 | color, x0, x2);
    else
        blendline(display, color, x0, x2);

}

void blit_tintline(struct blit_display *display, unsigned int color, int x0, int x2)
{

    blendline(display, color, x0, x2);

}

static void blitpcfbitmap(struct blit_display *display, int rx, int x0, int x2, unsigned int color, unsigned char *data, unsigned int width, unsigned int flip)
{

    unsigned int alpha = color >> 24;
    unsigned int solid = alpha == 0xFF || (display->opaque && alpha);
    unsigned int pixel = 0xFF000000 | color;
    unsigned int *linebuffer = display->linebuffer;
    int offset = rx - display->region.position.x;
    int r0 = (x0 > rx) ? x0 - rx : 0;
    int r1 = (x2 - rx < (int)width) ? x2 - rx : (int)width;

    if (alpha)
    {

        int r;

        for (r = r0; r < r1; r++)
        {

            if ((data[r >> 3] ^ flip) & (0x80 >> (r & 7)))
            {

                if (solid)
                    linebuffer[offset + r] = pixel;
                else
                    blendline(display, color, rx + r, rx + r + 1);

            }

        }

    }

}

void blit_text(struct blit_display *display, struct text_font *font, char *text, unsigned int length, int rx, int ry, int line, int x0, int x2, unsigned int ms, unsigned int me, unsigned int color)
{

    unsigned int size;
    unsigned int i;

    for (i = 0; i < length; i += size)
    {

        unsigned int codepoint;
        struct text_atlas *atlas;
        unsigned int lline;

        if (rx >= x2)
            break;

        if ((unsigned char)text[i] < 0x80)
        {

            atlas = &font->atlas[(unsigned char)text[i]];
            size = 1;

        }

        else
        {

            size = utf8_read(text + i, length - i, &codepoint);
            atlas = text_getatlas(font, codepoint);

        }

        lline = (line - ry) % font->lineheight - (font->lineheight - atlas->height) / 2;

        if (lline < atlas->height && rx + (int)atlas->width > x0)
            blitpcfbitmap(display, rx, x0, x2, color, atlas->bdata + lline * atlas->width, atlas->width, (i >= ms && i < me) ? 0xFF : 0);

        rx += atlas->width;

    }

}

void blit_iconarrowdown(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color)
{

    bliticon(display, &icons[BLIT_ICON_ARROWDOWN], region, line, x0, x2, color);

}

void blit_iconarrowleft(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color)
{

    bliticon(display, &icons[BLIT_ICON_ARROWLEFT], region, line, x0, x2, color);

}

void blit_iconarrowright(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color)
{

    bliticon(display, &icons[BLIT_ICON_ARROWRIGHT], region, line, x0, x2, color);

}

void blit_iconcritical(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color)
{

    bliticon(display, &icons[BLIT_ICON_CRITICAL], region, line, x0, x2, color);

}

void blit_iconcursor(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color)
{

    if (util_intersects(line, region->position.y, region->position.y + (int)region->size.h))
        blit_alphaline(display, color, util_max(x0, region->position.x), util_min(x2, region->position.x + (int)region->size.w));

}

void blit_icondirectory(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color)
{

    bliticon(display, &icons[BLIT_ICON_DIRECTORY], region, line, x0, x2, color);

}

void blit_iconerror(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color)
{

    bliticon(display, &icons[BLIT_ICON_ERROR], region, line, x0, x2, color);

}

void blit_iconfile(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color)
{

    bliticon(display, &icons[BLIT_ICON_FILE], region, line, x0, x2, color);

}

void blit_iconhamburger(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color)
{

    bliticon(display, &icons[BLIT_ICON_HAMBURGER], region, line, x0, x2, color);

}

void blit_iconinfo(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color)
{

    bliticon(display, &icons[BLIT_ICON_INFO], region, line, x0, x2, color);

}

void blit_iconmaximize(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color)
{

    bliticon(display, &icons[BLIT_ICON_MAXIMIZE], region, line, x0, x2, color);

}

void blit_iconpower(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color)
{

    bliticon(display, &icons[BLIT_ICON_POWER], region, line, x0, x2, color);

}

void blit_iconsettings(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color)
{

    bliticon(display, &icons[BLIT_ICON_SETTINGS], region, line, x0, x2, color);

}

void blit_iconwarning(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color)
{

    bliticon(display, &icons[BLIT_ICON_WARNING], region, line, x0, x2, color);

}

void blit_iconx(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color)
{

    bliticon(display, &icons[BLIT_ICON_X], region, line, x0, x2, color);

}

struct util_region blit_getmouseregion(unsigned int type, int mx, int my)
{

    struct mouse *mouse = &mice[type];

    return util_region(mx - mouse->hotx, my - mouse->hoty, mouse->image.width, mouse->image.height);

}

void blit_mouse(struct blit_display *display, unsigned int type, int mx, int my, int line, int x0, int x2)
{

    struct util_region region = blit_getmouseregion(type, mx, my);

    blitimage(display, &mice[type].image, region.position.x, region.position.y, line, x0, x2, 0);

}

void blit_frame(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int frame, unsigned int inset, unsigned int body)
{

    static struct linesegment line0[FRAME_LINE0] = {
        {REL0, REL2, 0, 0, FRAME_SHADOW}
    };
    static struct linesegment line1[FRAME_LINE1] = {
        {REL0, REL0, 0, 1, FRAME_SHADOW},
        {REL0, REL2, 1, -1, FRAME_LINE},
        {REL2, REL2, -1, 0, FRAME_SHADOW}
    };
    static struct linesegment line2[FRAME_LINE2] = {
        {REL0, REL0, 0, 1, FRAME_SHADOW},
        {REL0, REL0, 1, 2, FRAME_LINE},
        {REL0, REL2, 2, -2, FRAME_INSET},
        {REL2, REL2, -2, -1, FRAME_LINE},
        {REL2, REL2, -1, 0, FRAME_SHADOW}
    };
    static struct linesegment line3[FRAME_LINE3] = {
        {REL0, REL0, 0, 1, FRAME_SHADOW},
        {REL0, REL0, 1, 2, FRAME_LINE},
        {REL0, REL0, 2, 3, FRAME_INSET},
        {REL0, REL2, 3, -3, FRAME_BODY},
        {REL2, REL2, -3, -2, FRAME_INSET},
        {REL2, REL2, -2, -1, FRAME_LINE},
        {REL2, REL2, -1, 0, FRAME_SHADOW}
    };
    static struct rowsegment rows[FRAME_ROWS] = {
        {REL0, REL0, 0, 1, line0, FRAME_LINE0},
        {REL0, REL0, 1, 2, line1, FRAME_LINE1},
        {REL0, REL0, 2, 3, line2, FRAME_LINE2},
        {REL0, REL2, 3, -3, line3, FRAME_LINE3},
        {REL2, REL2, -3, -2, line2, FRAME_LINE2},
        {REL2, REL2, -2, -1, line1, FRAME_LINE1},
        {REL2, REL2, -1, 0, line0, FRAME_LINE0}
    };
    unsigned int colors[FRAME_COLORS];

    colors[FRAME_SHADOW] = cmap_get(CMAP_SHADOW);
    colors[FRAME_BODY] = body;
    colors[FRAME_INSET] = inset;
    colors[FRAME_LINE] = frame;

    blitsegment(display, rows, FRAME_ROWS, line, region, x0, x2, colors);

}

void blit_raw(struct blit_display *display, unsigned int *data, unsigned int *palette, unsigned int colors, unsigned int width, unsigned int height, int line, int x, int y, unsigned int w, unsigned int h, int x0, int x2)
{

    if (data && w && h)
    {

        int start = util_max(x0, x);
        int end = util_min(x2, x + w);

        if (util_intersects(line, y, y + h) && start < end)
        {

            unsigned int *row = data + (line - y) * height / h * width;
            unsigned int source = (start - x) * width / w;
            unsigned int remainder = (start - x) * width % w;
            unsigned int whole = width / w;
            unsigned int fraction = width % w;
            int i;

            for (i = start; i < end; i++)
            {

                unsigned int pixel = (palette) ? ((row[source] < colors) ? palette[row[source]] : 0) : row[source];
                unsigned int alpha = pixel >> 24;

                if (alpha == 0xFF || (display->opaque && alpha))
                    display->linebuffer[i - display->region.position.x] = 0xFF000000 | pixel;
                else if (alpha)
                    blendline(display, pixel, i, i + 1);

                source += whole;
                remainder += fraction;

                if (remainder >= w)
                {

                    remainder -= w;
                    source++;

                }

            }

        }

    }

}

void blit_setmouse(unsigned int type, struct blit_image *image, int hotx, int hoty)
{

    struct mouse *mouse = &mice[type];

    mouse->image.pixels = image->pixels;
    mouse->image.width = image->width;
    mouse->image.height = image->height;
    mouse->hotx = hotx;
    mouse->hoty = hoty;

}

void blit_seticon(unsigned int type, struct blit_image *image)
{

    icons[type].pixels = image->pixels;
    icons[type].width = image->width;
    icons[type].height = image->height;

}

void blit_initdisplay(struct blit_display *display, void *framebuffer, int x, int y, unsigned int w, unsigned int h, unsigned int bpp, unsigned int *linebuffer)
{

    display->framebuffer = framebuffer;
    display->bpp = bpp;
    display->linebuffer = linebuffer;
    display->region = util_region(x, y, w, h);

}

void blit(struct blit_display *display, int line, int x0, int x2)
{

    line -= display->region.position.y;
    x0 -= display->region.position.x;
    x2 -= display->region.position.x;

    if (display->bpp == 4)
    {

        buffer_copy((unsigned int *)display->framebuffer + (line * display->region.size.w) + x0, display->linebuffer + x0, (x2 - x0) * display->bpp);

    }

    else
    {

        unsigned char *pixel = (unsigned char *)display->framebuffer + (line * display->region.size.w + x0) * display->bpp;
        int x;

        for (x = x0; x < x2; x++)
        {

            unsigned int color = display->linebuffer[x];

            pixel[0] = color;
            pixel[1] = color >> 8;
            pixel[2] = color >> 16;
            pixel += display->bpp;

        }

    }

}

