#define RESOURCE_SERVER                 0x01
#define RESOURCE_INTERFACE              0x02
#define RESOURCE_MAILBOX                0x03
#define RESOURCE_BINARYFORMAT           0x04
#define RESOURCE_BUS                    0x05
#define RESOURCE_DRIVER                 0x06
#define RESOURCE_SERVICE                0x07
#define RESOURCE_DEBUGLOG               0x08
#define RESOURCE_UNIT                   0x09

struct resource
{

    struct list_item item;
    unsigned int type;
    void *data;
    unsigned int inode;
    struct list links;
    unsigned int (*place)(unsigned int target, struct message *message);

};

struct resource *resource_foreachtype_unsafe(struct resource *resource, unsigned int type);
struct resource *resource_foreachtype(struct resource *resource, unsigned int type);
void resource_lock(void);
void resource_unlock(void);
void resource_register(struct resource *resource);
void resource_unregister(struct resource *resource);
void resource_init(struct resource *resource, unsigned int type, void *data, unsigned int (*place)(unsigned int target, struct message *message));
void resource_setup(void);
