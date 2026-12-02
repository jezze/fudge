struct line_value
{

    char *start;
    unsigned int length;

};

unsigned int line_iskind(char *line, unsigned int length, char *kind);
struct line_value line_getvalue(char *line, unsigned int length, char *key);
