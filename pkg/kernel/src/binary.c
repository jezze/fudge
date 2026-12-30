#include <fudge.h>
#include "mmap.h"
#include "binary.h"

static struct list formats;

struct binary_format *binary_findformat(unsigned long base)
{

    struct list_item *item;
    unsigned int i;

    for (i = 0; (item = list_get(&formats, i)); i++)
    {

        struct binary_format *format = item->data;

        if (format->match(base))
            return format;

    }

    return 0;

}

void binary_registerformat(struct binary_format *format)
{

    list_add(&formats, &format->item);

}

void binary_initformat(struct binary_format *format, unsigned int (*match)(unsigned long base), unsigned long (*findsymbol)(unsigned long base, unsigned int count, char *symbol), unsigned long (*findentry)(unsigned long base), unsigned int (*map)(unsigned long base, unsigned int count, struct mmap_header *mheader))
{

    list_inititem(&format->item, format);

    format->match = match;
    format->findsymbol = findsymbol;
    format->findentry = findentry;
    format->map = map;

}

