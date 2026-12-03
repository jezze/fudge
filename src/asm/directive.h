#define DIRECTIVE_IFS                   32
#define DIRECTIVE_SECTIONSTACK          16

void directive_init(void);
void directive_startpass(void);
void directive_endpass(void);
unsigned int directive_skipping(void);
unsigned int directive_isconditional(struct line *line, struct token name);
unsigned int directive_handle(struct line *line, struct token name);
void directive_equate(struct line *line, struct token name);
void directive_checkend(struct line *line);
