#define KERNEL_CODESIZE                 0x600000
#define KERNEL_STACKSIZE                0x2000
#define KERNEL_VSTACK                   0x80000000
#define KERNEL_VMEM                     0x50000000
#define KERNEL_VMEMEND                  0x70000000
#define KERNEL_VWINDOW                  0xA0000000
#define KERNEL_VWINDOWEND               0xC0000000
#define KERNEL_VMMAP                    0xC0000000

struct mailbox *kernel_openchannel(unsigned int itask, unsigned int ichannel);
unsigned int kernel_getinodetask(unsigned int inode);
void kernel_despawn(unsigned int itask, unsigned int code);
void kernel_signal(unsigned int itask, unsigned int signal);
void kernel_announce(struct mailbox *mailbox, char *name);
void kernel_starttask(unsigned int itask, unsigned int iparent);
unsigned int kernel_loadtask(unsigned int itask, unsigned long base, unsigned int id, unsigned long mmap);
void kernel_freetask(unsigned int itask);
void kernel_destroytask(unsigned int itask, unsigned int from);
void kernel_setupevents(void);
