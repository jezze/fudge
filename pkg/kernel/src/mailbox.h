#define MAILBOX_KEEP                    1
#define MAILBOX_REPLYSLOTS              4

struct mailbox
{

    struct node node;
    struct service service;
    struct spinlock spinlock;
    struct task *task;
    unsigned int ichannel;
    struct list_item *items;
    unsigned int slots;
    struct list free;
    struct list queued;
    unsigned int pending;

};

unsigned int mailbox_send(struct mailbox *mailbox, struct task *sender, unsigned int page, unsigned int event, unsigned int count, unsigned int source);
unsigned int mailbox_answer(struct mailbox *mailbox, unsigned int page, unsigned int event, unsigned int count, unsigned int source);
unsigned int mailbox_pick(struct mailbox *mailbox, struct message_box *box, unsigned int flags);
unsigned int mailbox_reserve(struct mailbox *mailbox, unsigned int target);
void mailbox_release(struct mailbox *mailbox, unsigned int target);
void mailbox_fail(struct mailbox *mailbox, unsigned int target);
unsigned int mailbox_place(struct mailbox *mailbox, unsigned int keep, unsigned int source, unsigned int event, unsigned int count, void *data);
void mailbox_connect(struct mailbox *mailbox, struct task *task, unsigned int ichannel);
void mailbox_disconnect(struct mailbox *mailbox);
void mailbox_init(struct mailbox *mailbox, struct message_box *boxes, struct list_item *items, unsigned int slots);
