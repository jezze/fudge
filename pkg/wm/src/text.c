#include <fudge.h>
#include <abi.h>
#include "util.h"
#include "attr.h"
#include "text.h"

static unsigned short extras[TEXT_EXTRAS] = {
    0x20AC, 0x0000, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x0000, 0x017D, 0x0000,
    0x0000, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x0000, 0x017E, 0x0178
};

struct text_atlas *text_getatlas(struct text_font *font, unsigned int codepoint)
{

    if (codepoint >= 0x80 && (codepoint < 0xA0 || codepoint >= TEXT_GLYPHS))
    {

        unsigned int i;

        for (i = 0; i < TEXT_EXTRAS; i++)
        {

            if (extras[i] == codepoint)
                return &font->atlas[0x80 + i];

        }

    }

    else
    {

        return &font->atlas[codepoint];

    }

    return &font->atlas['?'];

}

unsigned int text_getrowinfo(struct text_rowinfo *rowinfo, struct text_font *font, char *text, unsigned int length, unsigned int wrap, unsigned int maxw, unsigned int offset)
{

    if (wrap == ATTR_WRAP_WORD && offset && text[offset - 1] != '\n')
    {

        while (offset < length && text[offset] == ' ')
            offset++;

    }

    if (offset < length)
    {

        unsigned int foundspace = 0;
        unsigned int foundchar = 0;
        unsigned int si = 0;
        unsigned int sw = 0;
        unsigned int sh = 0;
        unsigned int size;
        unsigned int i;

        rowinfo->istart = offset;
        rowinfo->iend = offset;
        rowinfo->length = 0;
        rowinfo->width = 0;
        rowinfo->height = 0;
        rowinfo->linebreak = 0;
        rowinfo->lineheight = font->lineheight;

        for (i = offset; i < length; i += size)
        {

            unsigned int codepoint;
            struct text_atlas *atlas;

            if ((unsigned char)text[i] < 0x80)
            {

                codepoint = text[i];
                size = 1;

            }

            else
                size = utf8_read(text + i, length - i, &codepoint);

            atlas = text_getatlas(font, codepoint);

            if (text[i] == '\n')
            {

                rowinfo->iend = i;
                rowinfo->length = rowinfo->iend - rowinfo->istart;
                rowinfo->linebreak = 1;

                return i + 1;

            }

            if (wrap == ATTR_WRAP_WORD)
            {

                if (text[i] == ' ')
                {

                    if (foundchar)
                    {

                        foundspace = 1;
                        si = i;
                        sw = rowinfo->width;
                        sh = rowinfo->height;

                    }

                }

                else
                {

                    foundchar = 1;

                }

            }

            if (rowinfo->width + atlas->width > maxw && i > offset && wrap != ATTR_WRAP_NONE)
            {

                if (wrap == ATTR_WRAP_WORD && foundspace)
                {

                    rowinfo->width = sw;
                    rowinfo->height = sh;
                    i = si;

                }

                rowinfo->iend = i;
                rowinfo->length = rowinfo->iend - rowinfo->istart;
                rowinfo->linebreak = 1;

                return i;

            }

            rowinfo->width = rowinfo->width + atlas->width;
            rowinfo->height = util_max(rowinfo->height, atlas->height);

        }

        rowinfo->iend = i;
        rowinfo->length = rowinfo->iend - rowinfo->istart;

    }

    else
    {

        return 0;

    }

    return length;

}

struct text_info text_info(struct text_font *font, char *text, unsigned int length, unsigned int wrap, unsigned int maxw, int firstrowx)
{

    struct text_rowinfo rowinfo;
    struct text_info textinfo;
    unsigned int offset = 0;

    textinfo.lastrow.x = firstrowx;
    textinfo.lastrow.y = 0;
    textinfo.width = 0;
    textinfo.height = 0;
    textinfo.rows = 0;

    while ((offset = text_getrowinfo(&rowinfo, font, text, length, wrap, maxw - firstrowx, offset)))
    {

        textinfo.lastrow.x = (rowinfo.linebreak) ? 0 : rowinfo.width + firstrowx;
        textinfo.lastrow.y += (rowinfo.linebreak) ? rowinfo.lineheight : 0;
        textinfo.width = util_max(textinfo.width, rowinfo.width + firstrowx);
        textinfo.height = textinfo.lastrow.y + rowinfo.lineheight;
        textinfo.rows++;

        firstrowx = 0;

    }

    return textinfo;

}

unsigned int text_getrowstart(struct text_font *font, char *text, unsigned int length, unsigned int row, unsigned int offset, unsigned int rownum, unsigned int wrap, unsigned int maxw, int firstrowx)
{

    struct text_rowinfo rowinfo;

    for (; row < rownum; row++)
    {

        offset = text_getrowinfo(&rowinfo, font, text, length, wrap, maxw - ((row) ? 0 : firstrowx), offset);

        if (!offset)
            return length;

    }

    return offset;

}

unsigned int text_getoffsetat(struct text_font *font, char *text, unsigned int length, unsigned int wrap, unsigned int halign, unsigned int maxw, int firstrowx, int x, int y)
{

    if (y >= 0)
    {

        struct text_rowinfo rowinfo;
        unsigned int offset = 0;
        unsigned int next;
        int cy = 0;

        while ((next = text_getrowinfo(&rowinfo, font, text, length, wrap, maxw - firstrowx, offset)))
        {

            if (y < cy + (int)rowinfo.lineheight)
            {

                int cx = firstrowx + text_getrowx(&rowinfo, halign, maxw - firstrowx);
                unsigned int size;
                unsigned int i;

                for (i = rowinfo.istart; i < rowinfo.iend; i += size)
                {

                    unsigned int codepoint;
                    int w;

                    size = utf8_read(text + i, rowinfo.iend - i, &codepoint);
                    w = text_getatlas(font, codepoint)->width;

                    if (x < cx + w / 2)
                        return i;

                    cx += w;

                }

                return rowinfo.iend;

            }

            cy += rowinfo.lineheight;
            firstrowx = 0;
            offset = next;

        }

        return length;

    }

    return 0;

}

int text_getrowx(struct text_rowinfo *rowinfo, unsigned int halign, unsigned int w)
{

    switch (halign)
    {

    case ATTR_HALIGN_LEFT:
        return 0;

    case ATTR_HALIGN_CENTER:
        return w / 2 - rowinfo->width / 2;

    case ATTR_HALIGN_RIGHT:
        return w - rowinfo->width;

    }

    return 0;

}

int text_getrowy(struct text_rowinfo *rowinfo, unsigned int valign, unsigned int h)
{

    switch (valign)
    {

    case ATTR_VALIGN_TOP:
        return 0;

    case ATTR_VALIGN_MIDDLE:
        return h / 2 - rowinfo->height / 2 - (rowinfo->lineheight - rowinfo->height) / 2;

    case ATTR_VALIGN_BOTTOM:
        return h - rowinfo->height;

    }

    return 0;

}

