#include <fudge.h>
#include <abi.h>
#include "cmap.h"

static char *names[CMAP_COLORS] = {"shadow", "frame", "accent", "background", "tint", "shade", "text-normal", "text-selected", "text-disabled", "cursor-body", "cursor-light"};
static unsigned int values[CMAP_COLORS];

unsigned int cmap_get(unsigned int color)
{

    return values[color];

}

unsigned int cmap_find(char *name, unsigned int length)
{

    unsigned int i;

    for (i = 0; i < CMAP_COLORS; i++)
    {

        if (cstring_length(names[i]) == length && buffer_match(names[i], name, length))
            return i;

    }

    return CMAP_COLORS;

}

static unsigned int mix(unsigned int color, unsigned int overlay)
{

    unsigned int a = overlay >> 24;
    unsigned int r = (((color >> 16) & 0xFF) * (255 - a) + ((overlay >> 16) & 0xFF) * a) / 255;
    unsigned int g = (((color >> 8) & 0xFF) * (255 - a) + ((overlay >> 8) & 0xFF) * a) / 255;
    unsigned int b = ((color & 0xFF) * (255 - a) + (overlay & 0xFF) * a) / 255;

    return (color & 0xFF000000) | (r << 16) | (g << 8) | b;

}

unsigned int cmap_tint(unsigned int color, unsigned int count)
{

    unsigned int i;

    for (i = 0; i < count; i++)
        color = mix(color, values[CMAP_TINT]);

    return color;

}

unsigned int cmap_shade(unsigned int color, unsigned int count)
{

    unsigned int i;

    for (i = 0; i < count; i++)
        color = mix(color, values[CMAP_SHADE]);

    return color;

}

void cmap_set(char *name, unsigned int value)
{

    unsigned int i;

    for (i = 0; i < CMAP_COLORS; i++)
    {

        if (cstring_match(names[i], name))
            values[i] = value;

    }

}

