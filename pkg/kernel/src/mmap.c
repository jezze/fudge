#include <fudge.h>
#include "mmap.h"

struct mmap_entry *mmap_find(struct mmap_header *header, unsigned long vaddress)
{

    unsigned int i;

    for (i = 0; i < header->nentries; i++)
    {

        struct mmap_entry *entry = &header->entries[i];

        if (vaddress >= entry->vaddress && vaddress < entry->vaddress + entry->size)
            return entry;

    }

    return 0;

}

struct mmap_entry *mmap_findphysical(struct mmap_header *header, unsigned long start, unsigned long end, unsigned long paddress, unsigned int size, unsigned int flags)
{

    unsigned int i;

    for (i = 0; i < header->nentries; i++)
    {

        struct mmap_entry *entry = &header->entries[i];

        if (entry->vaddress >= start && entry->vaddress < end && entry->paddress == paddress && entry->size >= size && entry->flags == flags)
            return entry;

    }

    return 0;

}

static struct mmap_entry *findoverlap(struct mmap_header *header, unsigned long vaddress, unsigned int size)
{

    unsigned int i;

    for (i = 0; i < header->nentries; i++)
    {

        struct mmap_entry *entry = &header->entries[i];

        if (entry->vaddress < vaddress + size && vaddress < entry->vaddress + entry->size)
            return entry;

    }

    return 0;

}

unsigned long mmap_findgap(struct mmap_header *header, unsigned long start, unsigned long end, unsigned int size)
{

    struct mmap_entry *entry;

    while (start < end && size <= end - start)
    {

        if (!(entry = findoverlap(header, start, size)))
            return start;

        start = (entry->vaddress + entry->size + PAGE_SIZE - 1) & ~(unsigned long)(PAGE_SIZE - 1);

    }

    return 0;

}

void mmap_setbinary(struct mmap_entry *entry, unsigned int foffset, unsigned int fsize)
{

    entry->foffset = foffset;
    entry->fsize = fsize;

}

struct mmap_entry *mmap_allocate(struct mmap_header *header, unsigned int type, unsigned long paddress, unsigned long vaddress, unsigned int size, unsigned int flags)
{

    if (header->nentries < MMAP_SLOTS)
    {

        struct mmap_entry *entry = &header->entries[header->nentries];

        entry->type = type;
        entry->paddress = paddress;
        entry->vaddress = vaddress;
        entry->size = size;
        entry->flags = flags;

        mmap_setbinary(entry, 0, 0);

        header->nentries++;

        return entry;

    }

    return 0;

}

void mmap_remove(struct mmap_header *header, struct mmap_entry *entry)
{

    header->nentries--;

    buffer_copy(entry, &header->entries[header->nentries], sizeof (struct mmap_entry));
    buffer_clear(&header->entries[header->nentries], sizeof (struct mmap_entry));

}

void mmap_initheader(struct mmap_header *header)
{

    header->nentries = 0;
    header->ntables = 0;

}

