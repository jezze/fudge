#define CORE_STATE_DEAD                 1
#define CORE_STATE_ACTIVE               2
#define CORE_STATE_ISOLATED             3

struct core
{

    unsigned int state;
    struct list fresh;
    struct list tasks;
    unsigned int itask;
    unsigned int ticks;
    unsigned int turn;
    unsigned int busy;
    unsigned int idle;
    unsigned int since;

};

void core_count(struct core *core, unsigned int counter);
void core_register(struct core *core);
void core_init(struct core *core);
