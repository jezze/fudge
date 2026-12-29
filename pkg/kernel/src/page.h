struct page_info
{

    unsigned int owner;
    unsigned int origin;
    unsigned int queued;

};

unsigned long page_getbase(void);
unsigned int page_getfree(void);
struct page_info *page_getinfo(unsigned int page);
unsigned int page_alloc(unsigned int itask);
unsigned int page_send(unsigned int itask, unsigned int page, struct mailbox *mailbox, unsigned int event, unsigned int count, unsigned int source);
unsigned int page_deliver(struct mailbox *mailbox, unsigned int event, unsigned int source, unsigned int count, void *data);
void page_picked(unsigned int itask, unsigned int page, unsigned long box);
unsigned int page_free(unsigned int itask, unsigned int page);
unsigned int page_hand(unsigned int itask, unsigned int page, unsigned int target);
void *page_borrow(unsigned int source, unsigned int page);
unsigned int page_answer(unsigned int target, unsigned int page, unsigned int event, unsigned int count, unsigned int source);
void page_raise(unsigned int inode);
void page_setstate(unsigned int inode, void *state);
void *page_reserve(void);
void page_unreserve(void *data);
void page_untask(unsigned int itask);
void page_setup(unsigned long address);
