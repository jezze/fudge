#include <fudge.h>
#include "gpt.h"

unsigned int gpt_read32(unsigned char *value)
{

    return (value[3] << 24) | (value[2] << 16) | (value[1] << 8) | value[0];

}

void gpt_write32(unsigned char *value, unsigned int data)
{

    value[0] = data;
    value[1] = data >> 8;
    value[2] = data >> 16;
    value[3] = data >> 24;

}

unsigned int gpt_crc32(unsigned int crc, void *data, unsigned int count)
{

    unsigned char *bytes = data;
    unsigned int i;

    for (i = 0; i < count; i++)
    {

        unsigned int bit;

        crc ^= bytes[i];

        for (bit = 0; bit < 8; bit++)
            crc = (crc >> 1) ^ ((crc & 1) ? 0xEDB88320 : 0);

    }

    return crc;

}

unsigned int gpt_isused(struct gpt_entry *entry)
{

    unsigned int i;

    for (i = 0; i < 16; i++)
    {

        if (entry->type[i])
            return 1;

    }

    return 0;

}

unsigned int gpt_validate(struct gpt_header *header)
{

    return buffer_match(header->signature, "EFI PART", 8) && gpt_read32(header->entrysize) >= sizeof (struct gpt_entry);

}

