#define MAILBOX_MAILSLOTS               1
#define MAILBOX_NOTIFY                  0
#define MAILBOX_MAIL                    1
#define MAILBOX_REPLYSLOTS              4

struct mailbox
{

    struct resource resource;
    struct service service;
    struct spinlock spinlock;
    unsigned int itask;
    unsigned int ichannel;
    struct list_item *items;
    unsigned int slots;
    struct list free;
    struct list queued;
    unsigned int pending;

};

void mailbox_queue(struct mailbox *mailbox, struct list_item *item, unsigned int source);
unsigned int mailbox_pick(struct mailbox *mailbox, struct message_box *boxes, unsigned int count, unsigned int flags);
unsigned int mailbox_reserve(struct mailbox *mailbox, unsigned int target);
void mailbox_release(struct mailbox *mailbox, unsigned int target);
void mailbox_fail(struct mailbox *mailbox, unsigned int target);
unsigned int mailbox_place(struct mailbox *mailbox, unsigned int mode, unsigned int source, unsigned int event, unsigned int count, void *data);
void mailbox_reset(struct mailbox *mailbox);
void mailbox_register(struct mailbox *mailbox, unsigned int itask, unsigned int ichannel);
void mailbox_init(struct mailbox *mailbox, struct message_box *boxes, struct list_item *items, unsigned int slots);
