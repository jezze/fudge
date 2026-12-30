struct page_info
{

    unsigned int owner;
    unsigned int origin;
    unsigned int queued;

};

unsigned long page_getbase(void);
unsigned int page_getfree(void);
struct page_info *page_getinfo(unsigned int page);
unsigned int page_alloc(struct task *task);
unsigned int page_send(struct task *task, unsigned int page, struct mailbox *mailbox, unsigned int event, unsigned int count, unsigned int source);
unsigned int page_deliver(struct mailbox *mailbox, unsigned int event, unsigned int count, unsigned int source, void *data);
void page_picked(struct task *task, unsigned int page, unsigned long box);
unsigned int page_free(struct task *task, unsigned int page);
unsigned int page_hand(struct task *task, unsigned int page, struct task *owner);
void *page_borrow(struct task *task, unsigned int page);
unsigned int page_answer(unsigned int target, unsigned int page, unsigned int event, unsigned int count, unsigned int source);
void page_untask(struct task *task);
void page_setup(unsigned long address);
