#define KERNEL_CODESIZE                 0x600000
#define KERNEL_STACKSIZE                0x2000
#define KERNEL_VSTACK                   0x80000000
#define KERNEL_VMEM                     0x50000000
#define KERNEL_VMEMEND                  0x70000000
#define KERNEL_VWINDOW                  0xA0000000
#define KERNEL_VWINDOWEND               0xC0000000
#define KERNEL_VMMAP                    0xC0000000

struct core *kernel_getcore(void);
unsigned int kernel_getchannelinode(unsigned int itask, unsigned int ichannel);
unsigned int kernel_getinodetask(unsigned int inode);
unsigned int kernel_linknode(struct resource *resource, unsigned int source);
unsigned int kernel_unlinknode(struct resource *resource, unsigned int source);
unsigned int kernel_continue(struct core *core);
void kernel_schedule(struct core *core, unsigned int counter);
void kernel_despawn(unsigned int itask, unsigned int code);
void kernel_signal(unsigned int itask, unsigned int signal);
unsigned int kernel_place(unsigned int source, unsigned int target, unsigned int event, unsigned int count, void *data);
unsigned int kernel_placetask(unsigned int itask, unsigned int source, unsigned int target, unsigned int event, unsigned int count, void *data, unsigned int page);
unsigned int kernel_announce(unsigned int inode, char *name);
unsigned int kernel_placelink(unsigned int target, struct message *message);
void kernel_notify(struct resource *resource, unsigned int event, unsigned int count, void *data);
void kernel_event(unsigned int event, unsigned int count, void *data);
void kernel_starttask(unsigned int itask);
unsigned int kernel_loadtask(unsigned int itask, unsigned long base, unsigned int id, unsigned long mmap);
unsigned long kernel_map(unsigned long paddress, unsigned int size, unsigned int flags);
void kernel_setcallback(struct core *(*getcore)(void), void (*assigncore)(unsigned int itask));
void kernel_setupevents(void);
void kernel_setup(void);
