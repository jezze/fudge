#include <fudge.h>
#include <hash.h>
#include "num.h"
#include "symbol.h"

#define KEYSIZE                         32

static struct symbol symbols[SYMBOL_MAX];
static unsigned int nsymbols;
static unsigned int hashtable[SYMBOL_HASHSIZE];
static char pool[SYMBOL_POOLSIZE];
static unsigned int poolused;
static char key[KEYSIZE];

static unsigned int hash(char *name, unsigned int length)
{

    return djb_hash(length, name) % SYMBOL_HASHSIZE;

}

void symbol_init(void)
{

    buffer_clear(symbols, sizeof (struct symbol) * SYMBOL_MAX);
    buffer_clear(hashtable, sizeof (unsigned int) * SYMBOL_HASHSIZE);

    nsymbols = 1;
    poolused = 1;
    pool[0] = '\0';

    symbol_create(".", 1);

    symbols[SYMBOL_DOT].flags = SYMBOL_FLAG_INTERNAL | SYMBOL_FLAG_DEFINED;

}

unsigned int symbol_find(char *name, unsigned int length)
{

    unsigned int index;

    for (index = hashtable[hash(name, length)]; index; index = symbols[index].next)
    {

        struct symbol *symbol = &symbols[index];

        if (symbol->length == length && buffer_match(&pool[symbol->name], name, length))
            return index;

    }

    return 0;

}

unsigned int symbol_create(char *name, unsigned int length)
{

    unsigned int index = symbol_find(name, length);

    if (!index)
    {

        if (nsymbols < SYMBOL_MAX && poolused + length + 1 <= SYMBOL_POOLSIZE)
        {

            unsigned int bucket;
            struct symbol *symbol;

            bucket = hash(name, length);
            index = nsymbols++;
            symbol = &symbols[index];
            symbol->name = poolused;
            symbol->length = length;
            symbol->next = hashtable[bucket];
            hashtable[bucket] = index;

            buffer_copy(&pool[poolused], name, length);

            poolused += length;
            pool[poolused++] = '\0';

        }

        else
        {

            return 0;

        }

    }

    return index;

}

struct symbol *symbol_get(unsigned int index)
{

    return &symbols[index];

}

unsigned int symbol_count(void)
{

    return nsymbols;

}

char *symbol_name(unsigned int index)
{

    return &pool[symbols[index].name];

}

unsigned int symbol_printable(unsigned int index)
{

    struct symbol *symbol = &symbols[index];
    unsigned int length;

    for (length = 0; length < symbol->length && (unsigned char)pool[symbol->name + length] >= ' '; length++);

    return length;

}

unsigned int symbol_istemporary(unsigned int index)
{

    struct symbol *symbol = &symbols[index];

    if (symbol->flags & SYMBOL_FLAG_INTERNAL)
        return 1;

    return symbol->length >= 2 && pool[symbol->name] == '.' && pool[symbol->name + 1] == 'L';

}

unsigned int symbol_isexternal(unsigned int index)
{

    return symbols[index].flags & (SYMBOL_FLAG_GLOBAL | SYMBOL_FLAG_WEAK);

}

static unsigned int makekey(char *digits, unsigned int length, unsigned int marker, unsigned int instance)
{

    unsigned int count;

    if (length + 12 <= KEYSIZE)
    {

        buffer_copy(key, digits, length);

        key[length] = marker;
        count = length + 1;

        if (marker == 2)
            count += cstring_write_value(key, KEYSIZE, instance, 10, 0, count);

    }

    else
    {

        return 0;

    }

    return count;

}

static unsigned int counter(char *digits, unsigned int length, unsigned int pass)
{

    unsigned int count = makekey(digits, length, 1, 0);
    unsigned int index = (count) ? symbol_create(key, count) : 0;

    if (index)
    {

        struct symbol *symbol;

        symbol = &symbols[index];
        symbol->flags |= SYMBOL_FLAG_INTERNAL;

        if (symbol->pass != pass)
        {

            symbol->pass = pass;
            symbol->value = num_make(0);

        }

    }

    else
    {

        return 0;

    }

    return index;

}

static unsigned int instance(char *digits, unsigned int length, unsigned int number)
{

    unsigned int count = makekey(digits, length, 2, number);
    unsigned int index = (count) ? symbol_create(key, count) : 0;

    if (index)
        symbols[index].flags |= SYMBOL_FLAG_INTERNAL;

    return index;

}

unsigned int symbol_numeric(char *digits, unsigned int length, unsigned int forward, unsigned int pass)
{

    unsigned int index = counter(digits, length, pass);

    if (!index)
        return 0;

    return instance(digits, length, symbols[index].value.low + forward);

}

unsigned int symbol_numericdefine(char *digits, unsigned int length, unsigned int pass)
{

    unsigned int index = counter(digits, length, pass);

    if (index)
    {

        symbols[index].value.low++;

    }

    else
    {

        return 0;

    }

    return instance(digits, length, symbols[index].value.low);

}

