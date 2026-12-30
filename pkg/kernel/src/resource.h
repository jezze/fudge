#define RESOURCE_SERVER                 0x01
#define RESOURCE_INTERFACE              0x02
#define RESOURCE_MAILBOX                0x03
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

void resource_init(struct resource *resource, unsigned int type, void *data, unsigned int (*place)(unsigned int target, struct message *message));
