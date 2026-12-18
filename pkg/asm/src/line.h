#define LINE_SIZE                       4096

struct token
{

    unsigned int start;
    unsigned int length;

};

struct line
{

    char data[LINE_SIZE];
    unsigned int count;
    unsigned int offset;
    unsigned int end;
    unsigned int next;

};

unsigned int line_isidentstart(unsigned int c);
unsigned int line_isident(unsigned int c);
unsigned int line_isdigit(unsigned int c);
unsigned int line_peek(struct line *line);
unsigned int line_peekat(struct line *line, unsigned int index);
void line_skipspace(struct line *line);
unsigned int line_accept(struct line *line, unsigned int c);
unsigned int line_atend(struct line *line);
struct token line_ident(struct line *line);
struct token line_word(struct line *line);
unsigned int line_match(struct line *line, struct token token, char *text);
char *line_text(struct line *line, struct token token);
unsigned int line_nextstatement(struct line *line, unsigned int separator);
struct token line_rest(struct line *line);
