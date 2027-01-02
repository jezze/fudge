#define CORE_RELOC_ABSOLUTE             1
#define CORE_RELOC_SIGNED               2
#define CORE_RELOC_PCREL                3
#define CORE_RELOC_BRANCH               4
#define CORE_RELOC_CALL                 5
#define CORE_RELOC_ADD                  6
#define CORE_RELOC_SUB                  7

struct arch
{

    char *name;
    unsigned int machine;
    unsigned int flags;
    unsigned int is64;
    unsigned int rela;
    unsigned int bigendian;
    unsigned int alignpower;
    unsigned int wordsize;
    unsigned int comment;
    unsigned int separator;
    void (*start)(void);
    void (*finish)(void);
    void (*label)(void);
    unsigned int (*directive)(struct line *line, struct token name);
    void (*instruction)(struct line *line, struct token name);
    void (*padding)(unsigned int count, unsigned int normal);
    unsigned int (*reloctype)(unsigned int kind, unsigned int size, unsigned int modifier, unsigned int external);

};

unsigned int io_read(void *buffer, unsigned int count, unsigned int offset);
unsigned int io_write(void *buffer, unsigned int count, unsigned int offset);
void io_error(unsigned int line, char *message, char *text, unsigned int length);
void core_error(char *message);
void core_errortoken(char *message, struct line *line, struct token token);
void core_errorlate(char *message);
void core_errorlatesymbol(char *message, unsigned int index);
unsigned int core_pass(void);
unsigned int core_isfinal(void);
struct arch *core_arch(void);
void core_define(unsigned int index, unsigned int section, struct num value, unsigned int equate);
unsigned int core_relaxnext(void);
unsigned int core_relaxislong(unsigned int index);
void core_relaxsetlong(unsigned int index);
void core_nothing(void);
unsigned int core_run(struct arch *arch);
