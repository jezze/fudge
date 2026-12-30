#define NODE_SERVER                     0x01
#define NODE_INTERFACE                  0x02
#define NODE_MAILBOX                    0x03
#define NODE_UNIT                       0x04

struct node
{

    struct list_item item;
    unsigned int type;
    void *data;
    unsigned int inode;
    struct list links;
    unsigned int (*place)(unsigned int target, struct message *message);

};

struct node *node_get(unsigned int inode);
unsigned int node_attach(struct node *node);
void node_detach(struct node *node);
unsigned int node_renew(unsigned int inode);
void node_setroot(struct node *node);
unsigned int node_islinked(struct node *node, unsigned int source);
unsigned int node_link(struct node *node, unsigned int source);
unsigned int node_unlink(struct node *node, unsigned int source);
unsigned int node_place(unsigned int source, unsigned int target, unsigned int event, unsigned int count, void *data);
unsigned int node_placelink(unsigned int target, struct message *message);
void node_notify(struct node *node, unsigned int event, unsigned int count, void *data);
void node_init(struct node *node, unsigned int type, void *data, unsigned int (*place)(unsigned int target, struct message *message));
void node_setup(void);
