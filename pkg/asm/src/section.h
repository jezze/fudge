#define SECTION_MAX                     64
#define SECTION_NAMESIZE                64
#define SECTION_CACHESIZE               512
#define SECTION_ALIGNS                  16384
#define SECTION_TYPE_PROGBITS           1
#define SECTION_TYPE_NOTE               7
#define SECTION_TYPE_NOBITS             8
#define SECTION_TYPE_INITARRAY          14
#define SECTION_TYPE_FINIARRAY          15
#define SECTION_TYPE_PREINITARRAY       16
#define SECTION_FLAG_WRITE              0x001
#define SECTION_FLAG_ALLOC              0x002
#define SECTION_FLAG_EXEC               0x004
#define SECTION_FLAG_MERGE              0x010
#define SECTION_FLAG_STRINGS            0x020
#define SECTION_FLAG_TLS                0x400

struct cache
{

    unsigned char data[SECTION_CACHESIZE];
    unsigned int count;
    unsigned int offset;

};

struct section
{

    char name[SECTION_NAMESIZE];
    unsigned int length;
    unsigned int type;
    unsigned int flags;
    unsigned int entsize;
    unsigned int align;
    unsigned int size;
    unsigned int lastsize;
    unsigned int base;
    unsigned int subsize;
    unsigned int nrelocs;
    unsigned int lastnrelocs;
    unsigned int normal;
    int stretch;
    unsigned int used;
    unsigned int index;
    unsigned int relindex;
    unsigned int symbolindex;
    unsigned int nameoffset;
    unsigned int relnameoffset;
    unsigned int fileoffset;
    unsigned int relfileoffset;
    struct cache data;
    struct cache rel;

};

void section_init(void);
void section_startpass(void);
void section_endpass(void);
unsigned int section_allocate(unsigned int index, unsigned int count, unsigned int alignment);
unsigned int section_changed(void);
unsigned int section_find(char *name, unsigned int length);
unsigned int section_create(char *name, unsigned int length);
struct section *section_get(unsigned int index);
unsigned int section_count(void);
void section_select(unsigned int index);
unsigned int section_current(void);
unsigned int section_offset(void);
void section_setdot(void);
void section_setnormal(unsigned int normal);
void section_emitbyte(unsigned int value);
void section_emitnum(struct num value, unsigned int size);
void section_emitexpr(struct expr *source, unsigned int size, unsigned int kind);
void section_emitreloc(struct expr *expr, unsigned int type, unsigned int whole);
unsigned int section_islocal(struct expr *target);
unsigned int section_isnear(struct expr *target, unsigned int address, int lowest, int highest);
void section_fill(unsigned int count, unsigned int value);
void section_align(unsigned int alignment, unsigned int fill, unsigned int fillsize, unsigned int max);
void section_recordalign(unsigned int alignment);
unsigned int section_alignseq(void);
int section_stretch(void);
void section_setstretch(int stretch);
void cache_put(struct cache *cache, unsigned int offset, unsigned int value);
void cache_putnum(struct cache *cache, unsigned int offset, struct num value, unsigned int size);
void cache_flush(struct cache *cache);
