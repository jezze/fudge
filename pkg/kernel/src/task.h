#define TASK_STATE_DEAD                 1
#define TASK_STATE_BLOCKED              2
#define TASK_STATE_ASSIGNED             3
#define TASK_STATE_RUNNING              4
#define TASK_STATE_ZOMBIE               5
#define TASK_SIGNAL_KILL                1
#define TASK_SIGNAL_BLOCK               2
#define TASK_SIGNAL_UNBLOCK             3
#define TASK_SIGNAL_YIELD               4

struct task_signals
{

    unsigned int kill;
    unsigned int block;
    unsigned int unblock;
    unsigned int yield;

};

struct task_thread
{

    unsigned long ip;
    unsigned long sp;

};

struct task
{

    struct task_signals signals;
    struct task_thread thread;
    struct spinlock spinlock;
    unsigned int id;
    unsigned int state;
    unsigned long mmap;
    unsigned int parent;
    unsigned int source;
    unsigned int code;
    unsigned int busy;
    unsigned int ticks;
    unsigned int near;
    unsigned int imailbox[MESSAGE_CHANNELS];

};

void task_signal(struct task *task, unsigned int signal);
unsigned int task_transition(struct task *task, unsigned int from, unsigned int to);
void task_load(struct task *task, unsigned long mmap, unsigned long ip, unsigned long sp);
void task_reset(struct task *task);
void task_init(struct task *task, unsigned int id);
