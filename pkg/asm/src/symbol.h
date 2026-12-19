#define SYMBOL_MAX                      32768
#define SYMBOL_HASHSIZE                 16384
#define SYMBOL_POOLSIZE                 0x80000
#define SYMBOL_DOT                      1
#define SYMBOL_FLAG_DEFINED             0x0001
#define SYMBOL_FLAG_GLOBAL              0x0002
#define SYMBOL_FLAG_WEAK                0x0004
#define SYMBOL_FLAG_LOCAL               0x0008
#define SYMBOL_FLAG_USED                0x0010
#define SYMBOL_FLAG_COMMON              0x0020
#define SYMBOL_FLAG_INTERNAL            0x0040
#define SYMBOL_FLAG_EQUATE              0x0080
#define SYMBOL_FLAG_RELOC               0x0100
#define SYMBOL_SECTION_UNDEFINED        0
#define SYMBOL_SECTION_ABSOLUTE         0xFFF1
#define SYMBOL_SECTION_COMMON           0xFFF2
#define SYMBOL_TYPE_NONE                0
#define SYMBOL_TYPE_OBJECT              1
#define SYMBOL_TYPE_FUNCTION            2
#define SYMBOL_VISIBILITY_INTERNAL      1
#define SYMBOL_VISIBILITY_HIDDEN        2
#define SYMBOL_VISIBILITY_PROTECTED     3

struct symbol
{

    unsigned int name;
    unsigned int length;
    unsigned int next;
    unsigned int section;
    struct num value;
    unsigned int size;
    unsigned int flags;
    unsigned int type;
    unsigned int visibility;
    unsigned int pass;
    unsigned int alignseq;
    unsigned int index;

};

void symbol_init(void);
unsigned int symbol_find(char *name, unsigned int length);
unsigned int symbol_create(char *name, unsigned int length);
struct symbol *symbol_get(unsigned int index);
unsigned int symbol_count(void);
char *symbol_name(unsigned int index);
unsigned int symbol_printable(unsigned int index);
unsigned int symbol_istemporary(unsigned int index);
unsigned int symbol_isexternal(unsigned int index);
unsigned int symbol_numeric(char *digits, unsigned int length, unsigned int forward, unsigned int pass);
unsigned int symbol_numericdefine(char *digits, unsigned int length, unsigned int pass);
