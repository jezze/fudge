#include <fudge.h>
#include <abi.h>
#include "port.h"

#define HEAPSIZE                        0x02000000
#define HEAPGROW                        0x00100000
#define FILES                           16
#define DESCRIPTORS                     8
#define PATHSIZE                        256
#define ERRORSIZE                       512
#define NUMBERSIZE                      32
#define STANDARDS                       2

struct block
{

    unsigned int size;
    unsigned int free;

};

struct port_file
{

    unsigned char *data;
    unsigned int size;
    unsigned int offset;
    unsigned int used;
    unsigned int writing;
    unsigned int capacity;
    char path[PATHSIZE];

};

struct descriptor
{

    unsigned int target;
    unsigned int id;
    unsigned int size;
    unsigned int offset;
    unsigned int used;

};

struct location
{

    unsigned int target;
    unsigned int id;
    unsigned int type;
    unsigned int size;

};

struct output
{

    char *out;
    size_t count;
    size_t offset;

};

struct spec
{

    unsigned int left;
    unsigned int zero;
    unsigned int plus;
    unsigned int space;
    unsigned int alternate;
    int width;
    int precision;

};

struct division
{

    uint64_t quotient;
    uint64_t remainder;

};

int errno;
static struct port_file files[FILES];
static struct port_file standard[STANDARDS];
static struct descriptor descriptors[DESCRIPTORS];
FILE *port_stdout = &standard[0];
FILE *port_stderr = &standard[1];
static unsigned int memtarget;
static unsigned int memid;
static unsigned char *heap;
static unsigned int heaptop;
static unsigned int heapsize;
static unsigned int rover;
static char root[PATHSIZE];
static char lasterror[ERRORSIZE];
static char *tokenizer;

void *memcpy(void *out, const void *in, size_t count)
{

    buffer_copy(out, (void *)in, count);

    return out;

}

void *memmove(void *out, const void *in, size_t count)
{

    unsigned char *o = out;
    const unsigned char *i = in;
    size_t k;

    if (o < i)
    {

        for (k = 0; k < count; k++)
            o[k] = i[k];

    }

    else
    {

        for (k = count; k > 0; k--)
            o[k - 1] = i[k - 1];

    }

    return out;

}

void *memset(void *out, int value, size_t count)
{

    unsigned char *o = out;
    size_t k;

    for (k = 0; k < count; k++)
        o[k] = value;

    return out;

}

int memcmp(const void *in1, const void *in2, size_t count)
{

    const unsigned char *i1 = in1;
    const unsigned char *i2 = in2;
    size_t k;

    for (k = 0; k < count; k++)
    {

        if (i1[k] != i2[k])
            return i1[k] - i2[k];

    }

    return 0;

}

void *memchr(const void *in, int c, size_t count)
{

    const unsigned char *i = in;
    size_t k;

    for (k = 0; k < count; k++)
    {

        if (i[k] == (unsigned char)c)
            return (void *)(i + k);

    }

    return 0;

}

size_t strlen(const char *in)
{

    size_t k = 0;

    while (in[k])
        k++;

    return k;

}

char *strcpy(char *out, const char *in)
{

    return memcpy(out, in, strlen(in) + 1);

}

char *strncpy(char *out, const char *in, size_t count)
{

    size_t k;

    for (k = 0; k < count && in[k]; k++)
        out[k] = in[k];

    for (; k < count; k++)
        out[k] = '\0';

    return out;

}

char *strcat(char *out, const char *in)
{

    strcpy(out + strlen(out), in);

    return out;

}

char *strncat(char *out, const char *in, size_t count)
{

    size_t length = strlen(out);
    size_t k;

    for (k = 0; k < count && in[k]; k++)
        out[length + k] = in[k];

    out[length + k] = '\0';

    return out;

}

int strncmp(const char *in1, const char *in2, size_t count)
{

    size_t k;

    for (k = 0; k < count; k++)
    {

        if (in1[k] != in2[k] || !in1[k])
            return (unsigned char)in1[k] - (unsigned char)in2[k];

    }

    return 0;

}

int strcmp(const char *in1, const char *in2)
{

    return strncmp(in1, in2, (size_t)-1);

}

int strncasecmp(const char *in1, const char *in2, size_t count)
{

    size_t k;

    for (k = 0; k < count; k++)
    {

        int c1 = tolower((unsigned char)in1[k]);
        int c2 = tolower((unsigned char)in2[k]);

        if (c1 != c2 || !c1)
            return c1 - c2;

    }

    return 0;

}

int strcasecmp(const char *in1, const char *in2)
{

    return strncasecmp(in1, in2, (size_t)-1);

}

char *strchr(const char *in, int c)
{

    size_t k;

    for (k = 0; in[k]; k++)
    {

        if (in[k] == (char)c)
            return (char *)in + k;

    }

    return (c) ? 0 : (char *)in + k;

}

char *strstr(const char *in, const char *needle)
{

    size_t length = strlen(needle);
    size_t k;

    for (k = 0; in[k]; k++)
    {

        if (!strncmp(in + k, needle, length))
            return (char *)in + k;

    }

    return (length) ? 0 : (char *)in;

}

char *strtok(char *in, const char *delimiters)
{

    char *start;

    if (in)
        tokenizer = in;

    if (tokenizer)
    {

        while (tokenizer[0] && strchr(delimiters, tokenizer[0]))
            tokenizer++;

        if (tokenizer[0])
        {

            start = tokenizer;

            while (tokenizer[0] && !strchr(delimiters, tokenizer[0]))
                tokenizer++;

            if (tokenizer[0])
            {

                tokenizer[0] = '\0';
                tokenizer++;

            }

            else
            {

                tokenizer = 0;

            }

        }

        else
        {

            tokenizer = 0;

            return 0;

        }

    }

    else
    {

        return 0;

    }

    return start;

}

char *strerror(int error)
{

    return "error";

}

int toupper(int c)
{

    return (c >= 'a' && c <= 'z') ? c - 'a' + 'A' : c;

}

int tolower(int c)
{

    return (c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c;

}

int isspace(int c)
{

    return c == ' ' || (c >= '\t' && c <= '\r');

}

int isdigit(int c)
{

    return c >= '0' && c <= '9';

}

int isxdigit(int c)
{

    return isdigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');

}

int isupper(int c)
{

    return c >= 'A' && c <= 'Z';

}

int islower(int c)
{

    return c >= 'a' && c <= 'z';

}

int isalpha(int c)
{

    return isupper(c) || islower(c);

}

int isalnum(int c)
{

    return isalpha(c) || isdigit(c);

}

static int digitvalue(int c)
{

    if (!isdigit(c))
    {

        if (c < 'a' || c > 'z')
        {

            if (c >= 'A' && c <= 'Z')
                return c - 'A' + 10;

        }

        else
        {

            return c - 'a' + 10;

        }

    }

    else
    {

        return c - '0';

    }

    return 36;

}

unsigned long strtoul(const char *in, char **end, int base)
{

    unsigned long value = 0;
    unsigned int negative = 0;
    const char *start = in;
    const char *p = in;

    while (isspace((unsigned char)p[0]))
        p++;

    if (p[0] == '-' || p[0] == '+')
    {

        negative = (p[0] == '-');
        p++;

    }

    if ((base == 0 || base == 16) && p[0] == '0' && (p[1] == 'x' || p[1] == 'X') && isxdigit((unsigned char)p[2]))
    {

        base = 16;
        p += 2;

    }

    else if (base == 0)
    {

        base = (p[0] == '0') ? 8 : 10;

    }

    start = p;

    while (digitvalue((unsigned char)p[0]) < base)
    {

        value = value * base + digitvalue((unsigned char)p[0]);
        p++;

    }

    if (end)
        end[0] = (char *)((p == start) ? in : p);

    return (negative) ? -value : value;

}

long strtol(const char *in, char **end, int base)
{

    return (long)strtoul(in, end, base);

}

double strtod(const char *in, char **end)
{

    const char *p = in;
    double value = 0;
    double scale = 1;
    unsigned int negative = 0;
    unsigned int digits = 0;

    while (isspace((unsigned char)p[0]))
        p++;

    if (p[0] == '-' || p[0] == '+')
    {

        negative = (p[0] == '-');
        p++;

    }

    for (; isdigit((unsigned char)p[0]); p++, digits++)
        value = value * 10 + (p[0] - '0');

    if (p[0] == '.')
    {

        for (p++; isdigit((unsigned char)p[0]); p++, digits++)
        {

            scale /= 10;
            value += (p[0] - '0') * scale;

        }

    }

    if (digits && (p[0] == 'e' || p[0] == 'E'))
    {

        char *after;
        long exponent = strtol(p + 1, &after, 10);

        if (after != p + 1)
        {

            p = after;

            for (; exponent > 0; exponent--)
                value *= 10;

            for (; exponent < 0; exponent++)
                value /= 10;

        }

    }

    if (end)
        end[0] = (char *)((digits) ? p : in);

    return (negative) ? -value : value;

}

int atoi(const char *in)
{

    return (int)strtol(in, 0, 10);

}

int abs(int value)
{

    return (value < 0) ? -value : value;

}

long labs(long value)
{

    return (value < 0) ? -value : value;

}

char *getenv(const char *name)
{

    return 0;

}

int system(const char *command)
{

    return -1;

}

static struct block *getblock(unsigned int offset)
{

    return (struct block *)(heap + offset);

}

/* the mem: file refuses writes past its end, so writing its last byte grows it */
static unsigned int grow(unsigned int size)
{

    if (size > heapsize)
    {

        unsigned char zero = 0;

        size = (size + HEAPGROW - 1) & ~(HEAPGROW - 1);

        if (size <= HEAPSIZE && fs_write(memtarget, memid, &zero, 1, size - 1) == 1)
        {

            heapsize = size;

        }

        else
        {

            return 0;

        }

    }

    return 1;

}

/* the rover must stay on a block boundary, so a merge that swallows it moves it back */
static void merge(struct block *block, unsigned int offset)
{

    while (offset + block->size < heaptop)
    {

        struct block *next = getblock(offset + block->size);

        if (!next->free)
            break;

        block->size += next->size;

    }

    if (rover > offset && rover < offset + block->size)
        rover = offset;

}

void *malloc(size_t size)
{

    unsigned int need = sizeof (struct block) + ((size + 7) & ~7);
    unsigned int offset = rover;

    if (heap)
    {

        unsigned int wrapped = 0;

        while (!wrapped || offset < rover)
        {

            struct block *block;

            if (offset >= heaptop)
            {

                if (wrapped)
                    break;

                wrapped = 1;
                offset = 0;

                continue;

            }

            block = getblock(offset);

            if (block->free)
            {

                merge(block, offset);

                if (block->size >= need)
                {

                    if (block->size - need >= sizeof (struct block) + 16)
                    {

                        struct block *rest = getblock(offset + need);

                        rest->size = block->size - need;
                        rest->free = 1;
                        block->size = need;

                    }

                    block->free = 0;
                    rover = offset;

                    return block + 1;

                }

            }

            offset += block->size;

        }

        if (grow(heaptop + need))
        {

            getblock(heaptop)->size = need;
            getblock(heaptop)->free = 0;
            heaptop += need;

        }

        else
        {

            return 0;

        }

    }

    else
    {

        return 0;

    }

    return getblock(heaptop - need) + 1;

}

void free(void *pointer)
{

    if (pointer)
    {

        struct block *block;
        unsigned int offset;

        block = (struct block *)pointer - 1;
        offset = (unsigned char *)block - heap;
        block->free = 1;

        merge(block, offset);

        if (offset + block->size >= heaptop)
        {

            heaptop = offset;

            if (rover >= heaptop)
                rover = 0;

        }

    }

}

void *realloc(void *pointer, size_t size)
{

    void *out;

    if (pointer)
    {

        unsigned int old;

        old = ((struct block *)pointer - 1)->size - sizeof (struct block);

        if (old < size)
        {

            out = malloc(size);

            if (out)
            {

                memcpy(out, pointer, old);
                free(pointer);

            }

        }

        else
        {

            return pointer;

        }

    }

    else
    {

        return malloc(size);

    }

    return out;

}

/* a path without a service is relative to the data directory */
static unsigned int resolve(char *out, const char *path)
{

    unsigned int offset = 0;

    if (!strncmp(path, "./", 2))
        path += 2;

    if (!strchr(path, ':'))
        offset += cstring_write(out, PATHSIZE, root, offset);

    offset += cstring_write(out, PATHSIZE, (char *)path, offset);
    offset += cstring_write_zero(out, PATHSIZE, offset);

    return offset < PATHSIZE;

}

static struct location locate(const char *path)
{

    struct location location;
    char full[PATHSIZE];

    buffer_clear(&location, sizeof (struct location));

    if (resolve(full, path))
    {

        struct record record;

        location.target = fs_auth(full);
        location.id = (location.target) ? fs_walk(location.target, 0, full) : 0;

        if (location.id && fs_stat(location.target, location.id, &record))
        {

            location.type = record.type;
            location.size = record.size;

        }

        else
        {

            location.id = 0;

        }

    }

    return location;

}

int access(const char *path, int mode)
{

    if (mode & W_OK)
        return -1;

    return (locate(path).id) ? 0 : -1;

}

int stat(const char *path, struct stat *out)
{

    struct location location = locate(path);

    if (location.id)
    {

        out->st_mode = (location.type == RECORD_TYPE_DIRECTORY) ? 0x4000 : 0x8000;
        out->st_size = location.size;

    }

    else
    {

        return -1;

    }

    return 0;

}

/* a binary file opened for writing is kept in memory and written on close */
static FILE *openwrite(const char *path)
{

    unsigned int i;

    for (i = 0; i < FILES; i++)
    {

        struct port_file *file = &files[i];

        if (file->used)
            continue;

        if (!resolve(file->path, path))
            return 0;

        file->data = 0;
        file->size = 0;
        file->offset = 0;
        file->capacity = 0;
        file->writing = 1;
        file->used = 1;

        return file;

    }

    return 0;

}

static unsigned int savefile(char *path, unsigned char *data, unsigned int size)
{

    char *name = path + fs_dirlength(path);
    unsigned int target = fs_auth(path);
    unsigned int parent = (target) ? fs_walkparent(target, path) : 0;
    unsigned int id = (parent) ? fs_walk(target, 0, path) : 0;

    if (parent && (!id || fs_remove(target, parent, id)))
    {

        id = fs_create(target, parent, RECORD_TYPE_NORMAL, name, cstring_length(name));

    }

    else
    {

        return 0;

    }

    return id && fs_write(target, id, data, size, 0) == size;

}

/* other files are only read, all at once */
FILE *fopen(const char *path, const char *mode)
{

    if (mode[0] != 'w' || !strchr(mode, 'b'))
    {

        if (mode[0] == 'r')
        {

            struct location location;

            location = locate(path);

            if (location.id && location.type == RECORD_TYPE_NORMAL)
            {

                unsigned int i;

                for (i = 0; i < FILES; i++)
                {

                    struct port_file *file = &files[i];

                    if (file->used)
                        continue;

                    file->data = malloc(location.size + 1);

                    if (!file->data)
                        return 0;

                    file->size = fs_read_full(location.target, location.id, file->data, location.size, 0);
                    file->offset = 0;
                    file->writing = 0;
                    file->used = 1;

                    return file;

                }

            }

        }

    }

    else
    {

        return openwrite(path);

    }

    return 0;

}

int fclose(FILE *file)
{

    int result = (file->writing && !savefile(file->path, file->data, file->size)) ? EOF : 0;

    free(file->data);

    file->used = 0;
    file->writing = 0;

    return result;

}

size_t fread(void *out, size_t size, size_t count, FILE *file)
{

    size_t total = size * count;

    if (!size || file->offset + total > file->size)
    {

        count = (size) ? (file->size - file->offset) / size : 0;
        total = size * count;

    }

    memcpy(out, file->data + file->offset, total);

    file->offset += total;

    return count;

}

size_t fwrite(const void *in, size_t size, size_t count, FILE *file)
{

    size_t total = size * count;

    if (file->writing && total)
    {

        if (file->offset + total > file->capacity)
        {

            unsigned int capacity = (file->offset + total) * 2;
            unsigned char *data = realloc(file->data, capacity);

            if (!data)
                return 0;

            file->data = data;
            file->capacity = capacity;

        }

        memcpy(file->data + file->offset, in, total);

        file->offset += total;

        if (file->offset > file->size)
            file->size = file->offset;

    }

    else
    {

        return 0;

    }

    return count;

}

int fseek(FILE *file, long offset, int whence)
{

    long base = (whence == SEEK_END) ? (long)file->size : (whence == SEEK_CUR) ? (long)file->offset : 0;

    if (base + offset >= 0 && base + offset <= (long)file->size)
    {

        file->offset = base + offset;

    }

    else
    {

        return -1;

    }

    return 0;

}

long ftell(FILE *file)
{

    return file->offset;

}

int fgetc(FILE *file)
{

    if (file->offset >= file->size)
        return EOF;

    return file->data[file->offset++];

}

char *fgets(char *out, int count, FILE *file)
{

    if (file->offset < file->size && count >= 1)
    {

        int k = 0;

        while (k < count - 1 && file->offset < file->size)
        {

            char c = file->data[file->offset++];

            out[k++] = c;

            if (c == '\n')
                break;

        }

        out[k] = '\0';

    }

    else
    {

        return 0;

    }

    return out;

}

int feof(FILE *file)
{

    return file->offset >= file->size;

}

void setbuf(FILE *file, char *buffer)
{

}

int remove(const char *path)
{

    return -1;

}

int unlink(const char *path)
{

    return -1;

}

int isatty(int fd)
{

    return 0;

}

char *mktemp(char *template)
{

    return template;

}

/* descriptors read straight from the service, so a wad is never held whole */
int open(const char *path, int flags, ...)
{

    if (!(flags & (O_WRONLY | O_RDWR | O_CREAT | O_TRUNC)))
    {

        struct location location;

        location = locate(path);

        if (location.id && location.type == RECORD_TYPE_NORMAL)
        {

            int i;

            for (i = 0; i < DESCRIPTORS; i++)
            {

                struct descriptor *descriptor = &descriptors[i];

                if (descriptor->used)
                    continue;

                descriptor->target = location.target;
                descriptor->id = location.id;
                descriptor->size = location.size;
                descriptor->offset = 0;
                descriptor->used = 1;

                return i;

            }

        }

    }

    return -1;

}

int close(int fd)
{

    if (fd >= 0 && fd < DESCRIPTORS)
    {

        descriptors[fd].used = 0;

    }

    else
    {

        return -1;

    }

    return 0;

}

int read(int fd, void *out, size_t count)
{

    unsigned int total;

    if (fd >= 0 && fd < DESCRIPTORS && descriptors[fd].used)
    {

        struct descriptor *descriptor;

        descriptor = &descriptors[fd];

        if (descriptor->offset + count > descriptor->size)
            count = descriptor->size - descriptor->offset;

        total = fs_read_full(descriptor->target, descriptor->id, out, count, descriptor->offset);
        descriptor->offset += total;

    }

    else
    {

        return -1;

    }

    return total;

}

off_t lseek(int fd, off_t offset, int whence)
{

    struct descriptor *descriptor;

    if (fd >= 0 && fd < DESCRIPTORS && descriptors[fd].used)
    {

        long base;

        descriptor = &descriptors[fd];
        base = (whence == SEEK_END) ? (long)descriptor->size : (whence == SEEK_CUR) ? (long)descriptor->offset : 0;

        if (base + offset >= 0)
        {

            descriptor->offset = base + offset;

        }

        else
        {

            return -1;

        }

    }

    else
    {

        return -1;

    }

    return descriptor->offset;

}

static struct division divide(uint64_t n, uint64_t d)
{

    struct division division;
    unsigned int i;

    division.quotient = 0;
    division.remainder = 0;

#ifdef __i386__
    /* when the quotient fits in 32 bits one divl does it, which is what the game's fixed point divisions mostly are */
    if (!(d >> 32) && (n >> 32) < d)
    {

        unsigned int quotient;
        unsigned int remainder;

        __asm__ ("divl %4" : "=a" (quotient), "=d" (remainder) : "0" ((unsigned int)n), "1" ((unsigned int)(n >> 32)), "rm" ((unsigned int)d));

        division.quotient = quotient;
        division.remainder = remainder;

        return division;

    }
#endif

    for (i = 64; i > 0; i--)
    {

        division.remainder = (division.remainder << 1) | ((n >> (i - 1)) & 1);

        if (division.remainder >= d)
        {

            division.remainder -= d;
            division.quotient |= (uint64_t)1 << (i - 1);

        }

    }

    return division;

}

static void put(struct output *output, char c)
{

    if (output->offset + 1 < output->count)
        output->out[output->offset] = c;

    output->offset++;

}

static void pad(struct output *output, char c, int count)
{

    for (; count > 0; count--)
        put(output, c);

}

/* the digits of a value, last first; a precision of zero prints nothing for zero */
static unsigned int digits(char *out, uint64_t value, unsigned int base, unsigned int upper, int precision)
{

    const char *set = (upper) ? "0123456789ABCDEF" : "0123456789abcdef";
    unsigned int count = 0;

    while (value || (!count && precision))
    {

        struct division division = divide(value, base);

        out[count++] = set[division.remainder];
        value = division.quotient;

    }

    while ((int)count < precision && count < NUMBERSIZE)
        out[count++] = '0';

    return count;

}

static void putdigits(struct output *output, struct spec *spec, char *prefix, char *number, unsigned int count)
{

    int length = strlen(prefix) + count;
    unsigned int i;

    if (!spec->left && !spec->zero)
        pad(output, ' ', spec->width - length);

    for (i = 0; prefix[i]; i++)
        put(output, prefix[i]);

    if (!spec->left && spec->zero)
        pad(output, '0', spec->width - length);

    for (i = count; i > 0; i--)
        put(output, number[i - 1]);

    if (spec->left)
        pad(output, ' ', spec->width - length);

}

static char *sign(struct spec *spec, unsigned int negative)
{

    if (!negative)
    {

        if (!spec->plus)
        {

            if (spec->space)
                return " ";

        }

        else
        {

            return "+";

        }

    }

    else
    {

        return "-";

    }

    return "";

}

static void putinteger(struct output *output, struct spec *spec, uint64_t value, unsigned int negative, unsigned int base, unsigned int upper)
{

    char number[NUMBERSIZE];
    char *prefix = sign(spec, negative);

    if (spec->alternate && base == 16 && value)
        prefix = (upper) ? "0X" : "0x";

    if (spec->precision >= 0)
        spec->zero = 0;

    putdigits(output, spec, prefix, number, digits(number, value, base, upper, (spec->precision < 0) ? 1 : spec->precision));

}

static void putfloat(struct output *output, struct spec *spec, double value)
{

    char number[NUMBERSIZE * 2];
    int precision = (spec->precision < 0) ? 6 : spec->precision;
    unsigned int negative = value < 0;
    uint64_t scale = 1;
    uint64_t whole;
    uint64_t fraction;
    unsigned int count = 0;
    int i;

    if (precision > 9)
        precision = 9;

    for (i = 0; i < precision; i++)
        scale *= 10;

    if (negative)
        value = -value;

    whole = (uint64_t)value;
    fraction = (uint64_t)((value - whole) * scale + 0.5);

    if (fraction >= scale)
    {

        whole++;
        fraction -= scale;

    }

    if (precision)
    {

        count = digits(number, fraction, 10, 0, precision);
        number[count++] = '.';

    }

    count += digits(number + count, whole, 10, 0, 1);

    putdigits(output, spec, sign(spec, negative), number, count);

}

static void putstring(struct output *output, struct spec *spec, const char *in)
{

    int length = 0;
    int i;

    if (!in)
        in = "(null)";

    while (in[length] && (spec->precision < 0 || length < spec->precision))
        length++;

    if (!spec->left)
        pad(output, ' ', spec->width - length);

    for (i = 0; i < length; i++)
        put(output, in[i]);

    if (spec->left)
        pad(output, ' ', spec->width - length);

}

int vsnprintf(char *out, size_t count, const char *fmt, va_list args)
{

    struct output output;
    size_t i;

    output.out = out;
    output.count = count;
    output.offset = 0;

    for (i = 0; fmt[i]; i++)
    {

        struct spec spec;
        unsigned int length = 0;
        char c;

        if (fmt[i] != '%')
        {

            put(&output, fmt[i]);

            continue;

        }

        buffer_clear(&spec, sizeof (struct spec));

        spec.precision = -1;

        for (i++; (c = fmt[i]); i++)
        {

            if (c == '-')
                spec.left = 1;
            else if (c == '0')
                spec.zero = 1;
            else if (c == '+')
                spec.plus = 1;
            else if (c == ' ')
                spec.space = 1;
            else if (c == '#')
                spec.alternate = 1;
            else
                break;

        }

        if (fmt[i] == '*')
        {

            spec.width = va_arg(args, int);
            i++;

            if (spec.width < 0)
            {

                spec.left = 1;
                spec.width = -spec.width;

            }

        }

        for (; isdigit((unsigned char)fmt[i]); i++)
            spec.width = spec.width * 10 + fmt[i] - '0';

        if (fmt[i] == '.')
        {

            spec.precision = 0;
            i++;

            if (fmt[i] == '*')
            {

                spec.precision = va_arg(args, int);
                i++;

            }

            for (; isdigit((unsigned char)fmt[i]); i++)
                spec.precision = spec.precision * 10 + fmt[i] - '0';

        }

        for (; fmt[i] == 'l' || fmt[i] == 'h' || fmt[i] == 'z'; i++)
        {

            if (fmt[i] == 'l')
                length++;

        }

        if (spec.left)
            spec.zero = 0;

        switch (fmt[i])
        {

        case 'd':
        case 'i':
            {

                int64_t value = (length > 1) ? va_arg(args, int64_t) : (length) ? va_arg(args, long) : va_arg(args, int);

                putinteger(&output, &spec, (value < 0) ? -(uint64_t)value : (uint64_t)value, value < 0, 10, 0);

            }

            break;

        case 'u':
        case 'x':
        case 'X':
        case 'o':
            {

                uint64_t value = (length > 1) ? va_arg(args, uint64_t) : (length) ? va_arg(args, unsigned long) : va_arg(args, unsigned int);
                unsigned int base = (fmt[i] == 'u') ? 10 : (fmt[i] == 'o') ? 8 : 16;

                putinteger(&output, &spec, value, 0, base, fmt[i] == 'X');

            }

            break;

        case 'p':
            spec.alternate = 1;

            putinteger(&output, &spec, (unsigned long)va_arg(args, void *), 0, 16, 0);

            break;

        case 'f':
        case 'F':
        case 'g':
        case 'e':
            putfloat(&output, &spec, va_arg(args, double));

            break;

        case 'c':
            {

                char text[2];

                text[0] = (char)va_arg(args, int);
                text[1] = '\0';

                putstring(&output, &spec, text);

            }

            break;

        case 's':
            putstring(&output, &spec, va_arg(args, const char *));

            break;

        case '%':
            put(&output, '%');

            break;

        case '\0':
            i--;

            break;

        }

    }

    if (count)
        out[(output.offset < count) ? output.offset : count - 1] = '\0';

    return output.offset;

}

int vsprintf(char *out, const char *fmt, va_list args)
{

    return vsnprintf(out, 0x7FFFFFFF, fmt, args);

}

int snprintf(char *out, size_t count, const char *fmt, ...)
{

    va_list args;
    int result;

    va_start(args, fmt);

    result = vsnprintf(out, count, fmt, args);

    va_end(args);

    return result;

}

int sprintf(char *out, const char *fmt, ...)
{

    va_list args;
    int result;

    va_start(args, fmt);

    result = vsprintf(out, fmt, args);

    va_end(args);

    return result;

}

/* what goes to stderr is kept, so the last error can be reported when the game exits; nothing else is shown */
int vfprintf(FILE *file, const char *fmt, va_list args)
{

    char text[ERRORSIZE];
    int result = vsnprintf(text, ERRORSIZE, fmt, args);

    if (file == port_stderr)
        strcpy(lasterror, text);

    return result;

}

int fprintf(FILE *file, const char *fmt, ...)
{

    va_list args;
    int result;

    va_start(args, fmt);

    result = vfprintf(file, fmt, args);

    va_end(args);

    return result;

}

int printf(const char *fmt, ...)
{

    va_list args;
    int result;

    va_start(args, fmt);

    result = vfprintf(port_stdout, fmt, args);

    va_end(args);

    return result;

}

int fputc(int c, FILE *file)
{

    return c;

}

char *port_lasterror(void)
{

    return lasterror;

}

static unsigned int inset(const char *set, unsigned int count, char c)
{

    unsigned int negate = (set[0] == '^');
    unsigned int i;

    for (i = negate; i < count; i++)
    {

        if (set[i] == c)
            return !negate;

    }

    return negate;

}

/* the conversions the game asks for: d i u x o f s c and [...], with widths and * */
int sscanf(const char *in, const char *fmt, ...)
{

    va_list args;
    unsigned int count = 0;
    size_t f;
    size_t i = 0;

    va_start(args, fmt);

    for (f = 0; fmt[f]; f++)
    {

        unsigned int suppress = 0;
        unsigned int length = 0;
        int width = 0;
        char c;

        if (isspace((unsigned char)fmt[f]))
        {

            while (isspace((unsigned char)in[i]))
                i++;

            continue;

        }

        if (fmt[f] != '%' || fmt[f + 1] == '%')
        {

            if (fmt[f] == '%')
                f++;

            if (in[i] != fmt[f])
                break;

            i++;

            continue;

        }

        f++;

        if (fmt[f] == '*')
        {

            suppress = 1;
            f++;

        }

        for (; isdigit((unsigned char)fmt[f]); f++)
            width = width * 10 + fmt[f] - '0';

        for (; fmt[f] == 'l' || fmt[f] == 'h'; f++)
        {

            if (fmt[f] == 'l')
                length++;

        }

        c = fmt[f];

        if (c != 'c' && c != '[')
        {

            while (isspace((unsigned char)in[i]))
                i++;

        }

        if (!in[i])
            break;

        if (c == 'd' || c == 'i' || c == 'u' || c == 'x' || c == 'o')
        {

            unsigned int base = (c == 'i') ? 0 : (c == 'x') ? 16 : (c == 'o') ? 8 : 10;
            char *end;
            long value = strtol(in + i, &end, base);

            if (end == in + i)
                break;

            i = end - in;

            if (!suppress)
            {

                if (length)
                    va_arg(args, long *)[0] = value;
                else
                    va_arg(args, int *)[0] = value;

            }

        }

        else if (c == 'f' || c == 'e' || c == 'g')
        {

            char *end;
            double value = strtod(in + i, &end);

            if (end == in + i)
                break;

            i = end - in;

            if (!suppress)
            {

                if (length)
                    va_arg(args, double *)[0] = value;
                else
                    va_arg(args, float *)[0] = value;

            }

        }

        else if (c == 's' || c == 'c' || c == '[')
        {

            char *out = (suppress) ? 0 : va_arg(args, char *);
            const char *set = fmt + f + 1;
            unsigned int setcount = 0;
            int k = 0;

            if (c == '[')
            {

                if (set[0] == '^')
                    setcount++;

                if (set[setcount] == ']')
                    setcount++;

                while (set[setcount] && set[setcount] != ']')
                    setcount++;

                f += setcount + 1;

            }

            if (!width)
                width = (c == 'c') ? 1 : 0x7FFFFFFF;

            while (in[i] && k < width)
            {

                if (c == 's' && isspace((unsigned char)in[i]))
                    break;

                if (c == '[' && !inset(set, setcount, in[i]))
                    break;

                if (out)
                    out[k] = in[i];

                i++;
                k++;

            }

            if (!k)
                break;

            if (out && c != 'c')
                out[k] = '\0';

        }

        else
        {

            break;

        }

        if (!suppress)
            count++;

    }

    va_end(args);

    return count;

}

#define PI                              3.14159265358979323846
#define LN2                             0.69314718055994530942

/* Newton's method on x scaled into [1, 4) */
double sqrt(double x)
{

    double scale = 1.0;
    double result;

    if (x > 0)
    {

        unsigned int i;

        while (x >= 4.0)
        {

            x *= 0.25;
            scale *= 2.0;

        }

        while (x < 1.0)
        {

            x *= 4.0;
            scale *= 0.5;

        }

        result = (x + 1.0) * 0.5;

        for (i = 0; i < 6; i++)
            result = (result + x / result) * 0.5;

    }

    else
    {

        return 0;

    }

    return result * scale;

}

/* the series for x within [-PI / 2, PI / 2] */
static double sinseries(double x)
{

    double term = x;
    double sum = x;
    unsigned int i;

    for (i = 1; i < 10; i++)
    {

        term *= -x * x / ((2 * i) * (2 * i + 1));
        sum += term;

    }

    return sum;

}

double sin(double x)
{

    x -= 2 * PI * floor(x / (2 * PI) + 0.5);

    if (x > PI / 2)
        x = PI - x;
    else if (x < -PI / 2)
        x = -PI - x;

    return sinseries(x);

}

double cos(double x)
{

    return sin(x + PI / 2);

}

double tan(double x)
{

    return sin(x) / cos(x);

}

/* atan(x) = 2 atan(x / (1 + sqrt(1 + x * x))), halved twice so the series gets below tan(PI / 8) */
static double atanseries(double x)
{

    double term;
    double sum = 0;
    unsigned int i;

    x = x / (1.0 + sqrt(1.0 + x * x));
    x = x / (1.0 + sqrt(1.0 + x * x));
    term = x;

    for (i = 0; i < 14; i++)
    {

        sum += term / (2 * i + 1);
        term *= -x * x;

    }

    return 4 * sum;

}

double atan2(double y, double x)
{

    if (x <= 0)
    {

        if (x >= 0)
        {

            if (y <= 0)
            {

                if (y < 0)
                    return -PI / 2;

            }

            else
            {

                return PI / 2;

            }

        }

        else
        {

            return (y >= 0) ? atanseries(y / x) + PI : atanseries(y / x) - PI;

        }

    }

    else
    {

        return atanseries(y / x);

    }

    return 0;

}


double atan(double x)
{

    return atan2(x, 1.0);

}

double asin(double x)
{

    return atan2(x, sqrt(1.0 - x * x));

}

double fabs(double x)
{

    return (x < 0) ? -x : x;

}

double floor(double x)
{

    double whole = (double)(int64_t)x;

    return (whole > x) ? whole - 1 : whole;

}

/* the natural logarithm of x scaled into [1, 2), from the series of 2 atanh((x - 1) / (x + 1)) */
static double logarithm(double x)
{

    double result = 0;
    double z;
    double term;
    double sum = 0;
    unsigned int i;

    while (x >= 2.0)
    {

        x *= 0.5;
        result += LN2;

    }

    while (x < 1.0)
    {

        x *= 2.0;
        result -= LN2;

    }

    z = (x - 1.0) / (x + 1.0);
    term = z;

    for (i = 0; i < 20; i++)
    {

        sum += term / (2 * i + 1);
        term *= z * z;

    }

    return result + 2 * sum;

}

/* x to the power y as 2 to the power y * log2(x), only for a positive x: e to the fraction's power by its series, then whole doublings */
double pow(double x, double y)
{

    double term = 1.0;
    double result = 1.0;

    if (x > 0)
    {

        double exponent;
        double whole;
        double fraction;
        unsigned int i;

        exponent = y * logarithm(x) / LN2;
        whole = floor(exponent);
        fraction = (exponent - whole) * LN2;

        for (i = 1; i < 20; i++)
        {

            term *= fraction / i;
            result += term;

        }

        for (; whole > 0; whole--)
            result *= 2.0;

        for (; whole < 0; whole++)
            result *= 0.5;

    }

    else
    {

        return 0;

    }

    return result;

}


/* conversions between 64-bit integers and doubles, which compilers for 32-bit targets may leave to these: the two halves of an integer each convert exactly */
double __floatundidf(uint64_t n)
{

    return (double)(unsigned int)(n >> 32) * 4294967296.0 + (double)(unsigned int)n;

}

double __floatdidf(int64_t n)
{

    return (n < 0) ? -__floatundidf(-(uint64_t)n) : __floatundidf(n);

}

/* from the bits of the double, since converting a double to an integer of any width may itself end up here */
uint64_t __fixunsdfdi(double x)
{

    union {double value; uint64_t bits;} number;
    unsigned int exponent;
    uint64_t mantissa;

    number.value = x;
    exponent = (unsigned int)(number.bits >> 52) & 0x7FF;
    mantissa = (number.bits & (((uint64_t)1 << 52) - 1)) | ((uint64_t)1 << 52);

    if (!(number.bits >> 63) && exponent >= 1023)
    {

        if (exponent >= 1023 + 64)
            return ~(uint64_t)0;

    }

    else
    {

        return 0;

    }

    return (exponent >= 1075) ? mantissa << (exponent - 1075) : mantissa >> (1075 - exponent);

}

int64_t __fixdfdi(double x)
{

    return (x < 0) ? -(int64_t)__fixunsdfdi(-x) : (int64_t)__fixunsdfdi(x);

}

int64_t __fixsfdi(float x)
{

    return __fixdfdi(x);

}

/* 64-bit shifts by a variable count, which compilers for 32-bit targets may leave to these: done on the two halves */
uint64_t __ashldi3(uint64_t n, int count)
{

    unsigned int low = (unsigned int)n;
    unsigned int high = (unsigned int)(n >> 32);

    if (count >= 32)
    {

        high = low << (count - 32);
        low = 0;

    }

    else if (count)
    {

        high = (high << count) | (low >> (32 - count));
        low <<= count;

    }

    return ((uint64_t)high << 32) | low;

}

uint64_t __lshrdi3(uint64_t n, int count)
{

    unsigned int low = (unsigned int)n;
    unsigned int high = (unsigned int)(n >> 32);

    if (count >= 32)
    {

        low = high >> (count - 32);
        high = 0;

    }

    else if (count)
    {

        low = (low >> count) | (high << (32 - count));
        high >>= count;

    }

    return ((uint64_t)high << 32) | low;

}

int64_t __ashrdi3(int64_t n, int count)
{

    unsigned int low = (unsigned int)n;
    int high = (int)(n >> 32);

    if (count >= 32)
    {

        low = (unsigned int)(high >> (count - 32));
        high >>= 31;

    }

    else if (count)
    {

        low = (low >> count) | ((unsigned int)high << (32 - count));
        high >>= count;

    }

    return (int64_t)(((uint64_t)(unsigned int)high << 32) | low);

}

uint64_t __udivdi3(uint64_t n, uint64_t d)
{

    return divide(n, d).quotient;

}

uint64_t __umoddi3(uint64_t n, uint64_t d)
{

    return divide(n, d).remainder;

}

int64_t __divdi3(int64_t n, int64_t d)
{

    uint64_t quotient = divide((n < 0) ? -(uint64_t)n : (uint64_t)n, (d < 0) ? -(uint64_t)d : (uint64_t)d).quotient;

    return ((n < 0) != (d < 0)) ? -(int64_t)quotient : (int64_t)quotient;

}

int64_t __moddi3(int64_t n, int64_t d)
{

    uint64_t remainder = divide((n < 0) ? -(uint64_t)n : (uint64_t)n, (d < 0) ? -(uint64_t)d : (uint64_t)d).remainder;

    return (n < 0) ? -(int64_t)remainder : (int64_t)remainder;

}

/* a mem: file of our own holds the heap, named doom and the first free number */
unsigned int port_init(char *path)
{

    unsigned int memparent;
    unsigned int i;

    cstring_write_zero(root, PATHSIZE, cstring_write(root, PATHSIZE, path, 0));

    memtarget = fs_auth("mem:");
    memparent = (memtarget) ? fs_walk(memtarget, 0, "mem:") : 0;

    for (i = 0; i < 64 && memparent && !memid; i++)
    {

        char name[32];

        cstring_write_fmt(name, 32, 0, "doom%u\\0", &i);

        memid = fs_create(memtarget, memparent, RECORD_TYPE_NORMAL, name, cstring_length(name));

    }

    if (memid)
        heap = fs_mmap(memtarget, memid, HEAPSIZE);

    return heap != 0;

}

void port_destroy(void)
{

    if (heap)
        fs_munmap(memtarget, memid);

    if (memid)
        fs_remove(memtarget, fs_walk(memtarget, 0, "mem:"), memid);

    heap = 0;
    memid = 0;

}

