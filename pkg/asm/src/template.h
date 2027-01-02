struct template
{

    char *name;
    char *args;
    unsigned int match;
    unsigned int flags;

};

void template_setup(struct template *templates, unsigned int count);
struct template *template_find(char *name, unsigned int length);
struct template *template_next(struct template *template);
