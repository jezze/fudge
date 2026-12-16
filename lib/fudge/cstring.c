#include "buffer.h"
#include "cstring.h"

#define UNITS                           7

static char *units[UNITS] = {" B", " KiB", " MiB", " GiB", " TiB", " PiB", " EiB"};

static unsigned int writedigits(char *out, unsigned int count, unsigned int value, unsigned int base, unsigned int padding, unsigned int negative)
{

    char *current = out;
    unsigned int num = value;
    unsigned int i;

    for (i = 1; i < count; i++)
    {

        *current++ = "0123456789abcdefghijklmnopqrstuvwxyz"[num % base];

        num /= base;

        if (!num && i >= padding)
            break;

    }

    if (negative)
    {

        *current++ = '-';

        i++;

    }

    current--;

    while (out < current)
    {

        char c = *current;

        *current-- = *out;
        *out++ = c;

    }

    return i;

}

static unsigned int writevalue(char *out, unsigned int count, int value, unsigned int base, unsigned int padding)
{

    return (value < 0) ? writedigits(out, count, 0 - (unsigned int)value, base, padding, 1) : writedigits(out, count, value, base, padding, 0);

}

static unsigned int writesize(void *out, unsigned int count, unsigned int value, unsigned int unit, unsigned int offset)
{

    char num[64];
    unsigned int remainder = 0;
    unsigned int scaled = 0;
    unsigned int start = offset;

    while (value >= 1024 && unit < UNITS - 1)
    {

        remainder = value % 1024;
        value /= 1024;
        unit++;
        scaled = 1;

    }

    offset += buffer_write(out, count, num, writedigits(num, 64, value, 10, 0, 0), offset);

    if (scaled)
    {

        unsigned int tenth = remainder * 10 / 1024;

        offset += buffer_write(out, count, ".", 1, offset);
        offset += buffer_write(out, count, num, writedigits(num, 64, tenth, 10, 0, 0), offset);

    }

    offset += cstring_write(out, count, units[unit], offset);

    return offset - start;

}

unsigned int cstring_length(char *in)
{

    unsigned int length = 0;

    while (*in++)
        length++;

    return length;

}

unsigned int cstring_length_zero(char *in)
{

    return cstring_length(in) + 1;

}

unsigned int cstring_match(char *in1, char *in2)
{

    unsigned int n1 = cstring_length_zero(in1);
    unsigned int n2 = cstring_length_zero(in2);

    return buffer_match(in1, in2, (n1 < n2) ? n1 : n2);

}

unsigned int cstring_match_substring(char *in1, char *in2)
{

    unsigned int n1 = cstring_length_zero(in1);
    unsigned int n2 = cstring_length(in2);

    return (n2 < n1) ? buffer_match(in1, in2, n2) : 0;

}

unsigned int cstring_isalpha(char c)
{

    if (c >= 'a' && c <= 'z')
        return 1;

    if (c >= 'A' && c <= 'Z')
        return 1;

    return 0;

}

unsigned int cstring_isdigit(char c)
{

    if (c >= '0' && c <= '9')
        return 1;

    return 0;

}

unsigned int cstring_toint(char c)
{

    if (c >= 'a')
        return c - 'a' + 10;

    if (c >= 'A')
        return c - 'A' + 10;

    if (c >= '0')
        return c - '0';

    return 0;

}

unsigned int cstring_read_value(char *in, unsigned int count, unsigned int base)
{

    unsigned int value = 0;
    unsigned int i;

    for (i = 0; i < count; i++)
        value = value * base + cstring_toint(in[i]);

    return value;

}

unsigned int cstring_write(char *out, unsigned int count, char *in, unsigned int offset)
{

    return buffer_write(out, count, in, cstring_length(in), offset);

}

unsigned int cstring_write_zero(char *out, unsigned int count, unsigned int offset)
{

    if (offset < count)
    {

        out[offset] = '\0';

        return 1;

    }

    else
    {

        out[count - 1] = '\0';

        return 0;

    }

}

unsigned int cstring_write_value(char *out, unsigned int count, int value, unsigned int base, unsigned int padding, unsigned int offset)
{

    char num[64];

    return buffer_write(out, count, num, writevalue(num, 64, value, base, padding), offset);

}

unsigned int cstring_write_fmtv(void *out, unsigned int count, unsigned int offset, char *fmt, void **args)
{

    unsigned int length = cstring_length(fmt);
    unsigned int escaped = 0;
    unsigned int interpreted = 0;
    unsigned int cargs = 0;
    unsigned int base = 10;
    unsigned int padding = 0;
    unsigned int start = offset;
    unsigned int isunsigned = 1;
    unsigned int unit = 0;
    unsigned int i;

    for (i = 0; i < length; i++)
    {

        char q = fmt[i];

        if (escaped)
        {

            switch (q)
            {

            case '0':
                q = 0;
                offset += buffer_write(out, count, &q, 1, offset);

                break;

            }

            escaped = 0;

        }

        else if (interpreted)
        {

            char num[64];
            unsigned int uvalue;
            int ivalue;
            char *svalue;

            switch (q)
            {

            case '0':
                padding = 0;

                break;

            case '1':
                padding = 1;

                break;

            case '2':
                padding = 2;

                break;

            case '4':
                padding = 4;

                break;

            case '8':
                padding = 8;

                break;

            case '>':
                padding = padding >> 1;

                break;

            case '<':
                padding = padding << 1;

                break;

            case 'B':
                base = 2;

                break;

            case 'O':
                base = 8;

                break;

            case 'D':
                base = 10;

                break;

            case 'H':
                base = 16;

                break;

            case 'K':
                unit = 1;

                break;

            case 'M':
                unit = 2;

                break;

            case '-':
                isunsigned = 0;

                break;

            case '+':
                isunsigned = 1;

                break;

            case 'c':
                if (isunsigned)
                {

                    unsigned char value;

                    buffer_copy(&value, args[cargs++], sizeof (unsigned char));
                    offset += buffer_write(out, count, num, writevalue(num, 64, value, base, padding), offset);

                }

                else
                {

                    signed char value;

                    buffer_copy(&value, args[cargs++], sizeof (signed char));
                    offset += buffer_write(out, count, num, writevalue(num, 64, value, base, padding), offset);

                }

                interpreted = 0;
                padding = 0;
                base = 10;

                break;

            case 'h':
                if (isunsigned)
                {

                    unsigned short value;

                    buffer_copy(&value, args[cargs++], sizeof (unsigned short));
                    offset += buffer_write(out, count, num, writevalue(num, 64, value, base, padding), offset);

                }

                else
                {

                    signed short value;

                    buffer_copy(&value, args[cargs++], sizeof (signed short));
                    offset += buffer_write(out, count, num, writevalue(num, 64, value, base, padding), offset);

                }

                interpreted = 0;
                padding = 0;
                base = 10;

                break;

            case 'u':
                buffer_copy(&uvalue, args[cargs++], sizeof (unsigned int));
                offset += buffer_write(out, count, num, writedigits(num, 64, uvalue, base, padding, 0), offset);
                interpreted = 0;
                padding = 0;
                base = 10;

                break;

            case 'i':
                buffer_copy(&ivalue, args[cargs++], sizeof (int));
                offset += buffer_write(out, count, num, writevalue(num, 64, ivalue, base, padding), offset);
                interpreted = 0;
                padding = 0;
                base = 10;

                break;

            case 'b':
                buffer_copy(&uvalue, args[cargs++], sizeof (unsigned int));
                offset += writesize(out, count, uvalue, unit, offset);
                interpreted = 0;
                padding = 0;
                base = 10;
                unit = 0;

                break;

            case 's':
                svalue = ((char *)args[cargs++]);
                offset += buffer_write(out, count, svalue, cstring_length(svalue), offset);
                interpreted = 0;
                padding = 0;
                base = 10;

                break;

            case 'w':
                svalue = ((char *)args[cargs++]);
                buffer_copy(&uvalue, args[cargs++], sizeof (unsigned int));
                offset += buffer_write(out, count, svalue, uvalue, offset);
                interpreted = 0;
                padding = 0;
                base = 10;

                break;

            default:
                interpreted = 0;
                padding = 0;
                base = 10;
                unit = 0;

                break;

            }

        }

        else
        {

            switch (q)
            {

            case '%':
                interpreted = 1;

                break;

            case '\\':
                escaped = 1;

                break;

            default:
                offset += buffer_write(out, count, &q, 1, offset);

                break;

            }

        }

    }

    return offset - start;

}

