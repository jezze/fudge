#include <fudge.h>
#include <abi.h>
#include "cmap.h"

static char *names[CMAP_COLORS] = {"shadow", "frame-normal", "frame-hover", "frame-focus", "frame-accent", "inset", "inset-raised", "inset-accent", "background-dark", "background-normal", "background-light", "background-light-hover", "background-light-focus", "background-accent", "text-normal", "text-selected", "text-disabled", "cursor-shadow", "cursor-body", "cursor-light"};
static unsigned int values[CMAP_COLORS];

unsigned int cmap_get(unsigned int color)
{

    return values[color];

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

