#define KERNEL_CODESIZE                 0x600000
#define KERNEL_STACKSIZE                0x2000
#define KERNEL_VSTACK                   0x80000000
#define KERNEL_VMEM                     0x50000000
#define KERNEL_VMEMEND                  0x70000000
#define KERNEL_VWINDOW                  0xA0000000
#define KERNEL_VWINDOWEND               0xC0000000
#define KERNEL_VMMAP                    0xC0000000

struct mailbox *kernel_openchannel(struct task *task, unsigned int ichannel);
void kernel_despawn(struct task *task, unsigned int code);
void kernel_announce(struct mailbox *mailbox, char *name);
void kernel_starttask(struct task *task, struct task *parent);
unsigned int kernel_loadtask(struct task *task, unsigned long base, unsigned int id, unsigned long mmap);
void kernel_freetask(struct task *task);
void kernel_destroytask(struct task *task, unsigned int from);
void kernel_setup(void);
