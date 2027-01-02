#include <fudge.h>
#include <hash.h>
#include "template.h"

#define HASHSIZE                        4096

static struct template *table;
static unsigned int total;
static unsigned short hashtable[HASHSIZE];

static unsigned int samename(struct template *template, char *name, unsigned int length)
{

    return cstring_length(template->name) == length && buffer_match(template->name, name, length);

}

void template_setup(struct template *templates, unsigned int count)
{

    unsigned int i;

    table = templates;
    total = count;

    buffer_clear(hashtable, sizeof (unsigned short) * HASHSIZE);

    for (i = 0; i < count; i++)
    {

        char *name = templates[i].name;
        unsigned int length = cstring_length(name);

        if (!i || !samename(&templates[i - 1], name, length))
        {

            unsigned int bucket;

            for (bucket = djb_hash(length, name) % HASHSIZE; hashtable[bucket]; bucket = (bucket + 1) % HASHSIZE);

            hashtable[bucket] = i + 1;

        }

    }

}

struct template *template_find(char *name, unsigned int length)
{

    unsigned int bucket;

    for (bucket = djb_hash(length, name) % HASHSIZE; hashtable[bucket]; bucket = (bucket + 1) % HASHSIZE)
    {

        struct template *template = &table[hashtable[bucket] - 1];

        if (samename(template, name, length))
            return template;

    }

    return 0;

}

struct template *template_next(struct template *template)
{

    struct template *next = template + 1;

    return (next < table + total && samename(next, template->name, cstring_length(template->name))) ? next : 0;

}

