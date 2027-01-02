#define POOL_CORES                      256
#define POOL_TASKMMUSIZE                0x20000
#define POOL_TASKS                      32
#define POOL_MAILBOXES                  (POOL_TASKS * MESSAGE_CHANNELS)
#define POOL_MAILSLOTS                  ((POOL_TASKS - 1) * MESSAGE_SLOTS + (POOL_MAILBOXES - POOL_TASKS) * MAILBOX_REPLYSLOTS)
#define POOL_TASKNODES                  8
#define POOL_NODES                      (256 + POOL_TASKS * POOL_TASKNODES)
#define POOL_GENERATIONS                (0xFFFFFFFF / POOL_NODES)
#define POOL_LINKS                      (POOL_TASKS * POOL_TASKNODES)

struct core *pool_getcore(unsigned int icore);
struct mailbox *pool_getmailbox(unsigned int imailbox);
struct mailbox *pool_getnodemailbox(unsigned int inode);
struct task *pool_gettask(unsigned int itask);
struct task *pool_getnodetask(unsigned int inode);
unsigned int pool_pickcorefrom(struct list *list);
unsigned int pool_allocmailbox(unsigned int ichannel);
unsigned int pool_alloctask(void);
unsigned int pool_picktaskfrom(struct list *list);
void pool_freemailbox(unsigned int imailbox);
void pool_freetask(unsigned int itask);
void pool_failmailboxes(unsigned int inode);
void pool_placecore(unsigned int icore, struct list *list);
void pool_placetask(unsigned int itask, struct list *list);
void pool_placetaskfirst(unsigned int itask, struct list *list);
void pool_setup(void);
