#define REGEXP_NODES                    1024
#define REGEXP_CAPTURES                 10
#define REGEXP_IGNORECASE               1
#define REGEXP_MULTILINE                2
#define REGEXP_DOTALL                   4

struct regexp_node
{

    unsigned int type;
    unsigned int value;
    unsigned int negated;
    unsigned int min;
    unsigned int max;
    unsigned int lazy;
    unsigned int child;
    unsigned int alternative;
    unsigned int next;

};

struct regexp_capture
{

    int start;
    int end;

};

struct regexp_name
{

    unsigned int start;
    unsigned int length;
    unsigned int group;

};

struct regexp
{

    char *pattern;
    char *text;
    int length;
    unsigned int offset;
    unsigned int ignorecase;
    unsigned int failed;
    unsigned int groups;
    unsigned int steps;
    unsigned int depth;
    unsigned int multiline;
    unsigned int dotall;
    int target;
    struct regexp_name names[REGEXP_CAPTURES];
    unsigned int namecount;
    struct regexp_node nodes[REGEXP_NODES];
    unsigned int nodecount;
    struct regexp_capture captures[REGEXP_CAPTURES];

};

unsigned int regexp_compile(struct regexp *re, char *pattern, unsigned int flags);
int regexp_search(struct regexp *re, char *text, unsigned int length, int start);
unsigned int regexp_findname(struct regexp *re, char *name, unsigned int length);
