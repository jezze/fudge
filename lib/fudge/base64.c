#include "base64.h"

static unsigned char base64_table[65] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

unsigned int base64_decode(unsigned char *src, unsigned int len, unsigned char *out)
{

    unsigned char dtable[256];
    unsigned int count;
    unsigned int i;

    for (i = 0; i < 256; i++)
        dtable[i] = 0x80;

    for (i = 0; i < 64; i++)
        dtable[base64_table[i]] = (unsigned char)i;

    dtable['='] = 0;
    count = 0;

    for (i = 0; i < len; i++)
    {

        if (dtable[src[i]] != 0x80)
            count++;

    }

    if (count != 0 && !(count % 4))
    {

        unsigned char *pos = out;
        unsigned char block[4];
        int pad = 0;

        count = 0;

        for (i = 0; i < len; i++)
        {

            unsigned char tmp = dtable[src[i]];

            if (tmp == 0x80)
                continue;

            if (src[i] == '=')
                pad++;

            block[count] = tmp;
            count++;

            if (count == 4)
            {

                *pos++ = (block[0] << 2) | (block[1] >> 4);
                *pos++ = (block[1] << 4) | (block[2] >> 2);
                *pos++ = (block[2] << 6) | block[3];
                count = 0;

                if (pad)
                {

                    if (pad == 1)
                        pos--;
                    else if (pad == 2)
                        pos -= 2;
                    else
                        return 0;

                    break;

                }

            }

        }

        return pos - out;

    }

    return 0;

}

