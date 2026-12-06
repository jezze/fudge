#define BIND_ACTION_CLOSE               1
#define BIND_ACTION_NEXT                2
#define BIND_ACTION_PREVIOUS            3
#define BIND_ACTION_RUN                 4
#define BIND_ACTION_SCROLLDOWN          5
#define BIND_ACTION_SCROLLUP            6
#define BIND_ACTION_SWAP                7
#define BIND_ACTION_FOCUSNEXT           8
#define BIND_ACTION_FOCUSPREVIOUS       9
#define BIND_ACTION_MARKALL             10
#define BIND_ACTION_COPY                11
#define BIND_ACTION_CUT                 12
#define BIND_ACTION_PASTE               13
#define BIND_ACTION_NEXTVIDEO           14
#define BIND_ACTION_PREVIOUSVIDEO       15
#define BIND_ACTION_MOVENEXTVIDEO       16
#define BIND_ACTION_MOVEPREVIOUSVIDEO   17
#define BIND_COMMANDSIZE                128

struct bind_binding
{

    unsigned int key;
    unsigned int mod;
    unsigned int action;
    char command[BIND_COMMANDSIZE];

};

void bind_add(char *key, char *mod, char *action, char *command);
void bind_reset(void);
struct bind_binding *bind_find(unsigned int key, unsigned int mod);
