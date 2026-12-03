#define INPUT_CHUNKSIZE                 4096
#define INPUT_FRAMES                    16
#define INPUT_MACROS                    64
#define INPUT_NAMESIZE                  32
#define INPUT_PARAMS                    16
#define INPUT_PARAMSIZE                 256
#define INPUT_ARGSIZE                   1024

void input_start(void);
unsigned int input_next(struct line *line);
unsigned int input_linenumber(void);
void input_definemacro(struct line *line);
unsigned int input_findmacro(char *name, unsigned int length);
void input_expand(unsigned int index, struct line *line);
void input_exitmacro(void);
void input_repeat(unsigned int count);
void input_stop(void);
