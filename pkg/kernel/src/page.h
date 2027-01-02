#define PAGE_SENT                       0
#define PAGE_RECEIVED                   1
#define PAGE_ACCOUNTS                   2

struct page_info
{

    unsigned int owner;
    unsigned int origin;
    unsigned int account;
    unsigned int queued;

};

unsigned long page_getbase(void);
unsigned int page_getfree(void);
struct list_item *page_getitem(unsigned int page);
struct page_info *page_getinfo(unsigned int page);
unsigned int page_alloc(struct task *task, unsigned int account);
unsigned int page_allocrow(struct task *task, unsigned int account, unsigned int count);
void page_wait(struct task *task);
unsigned int page_place(struct task *task, unsigned int page, struct task *owner);
void page_pick(struct task *task, unsigned int page, unsigned int held, unsigned long box);
unsigned int page_free(struct task *task, unsigned int page);
unsigned int page_hand(struct task *task, unsigned int page, struct task *owner);
void *page_borrow(struct task *task, unsigned int page);
void page_untask(struct task *task);
void page_setup(unsigned long address);
