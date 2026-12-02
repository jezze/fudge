#include "buffer.h"
#include "cstring.h"
#include "line.h"

unsigned int line_iskind(char *line, unsigned int length, char *kind)
{

    unsigned int count = cstring_length(kind);

    return count <= length && buffer_match(line, kind, count) && (count == length || buffer_match(line + count, " ", 1));

}

struct line_value line_getvalue(char *line, unsigned int length, char *key)
{

    struct line_value value;
    unsigned int count = cstring_length(key);
    unsigned int offset = buffer_findbyte(line, length, ' ') + 1;

    value.start = line + length;
    value.length = 0;

    while (offset < length)
    {

        unsigned int open = offset + buffer_findbyte(line + offset, length - offset, '"');
        unsigned int close = (open < length) ? open + 1 + buffer_findbyte(line + open + 1, length - open - 1, '"') : length;

        if (close >= length)
            break;

        if (open - offset == count + 1 && buffer_match(line + offset, key, count) && buffer_match(line + open - 1, " ", 1))
        {

            value.start = line + open + 1;
            value.length = close - open - 1;

            break;

        }

        offset = close + 2;

    }

    return value;

}

