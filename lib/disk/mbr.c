#include "mbr.h"

unsigned int mbr_read32(unsigned char *value)
{

    return ((unsigned int)value[3] << 24) | (value[2] << 16) | (value[1] << 8) | value[0];

}

void mbr_write32(unsigned char *value, unsigned int data)
{

    value[0] = data;
    value[1] = data >> 8;
    value[2] = data >> 16;
    value[3] = data >> 24;

}

unsigned int mbr_validate(struct mbr *mbr)
{

    return (mbr->signature[0] == 0x55 && mbr->signature[1] == 0xAA);

}

