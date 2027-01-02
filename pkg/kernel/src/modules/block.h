#define BLOCK_TYPE_READ                 1
#define BLOCK_TYPE_WRITE                2
#define BLOCK_LIMIT                     (4 * PAGE_SIZE)

struct block_session
{

    unsigned int type;
    unsigned int source;
    unsigned long buffer;
    unsigned int sector;
    unsigned int count;
    unsigned int offset;

};

struct block_interface
{

    struct node node;
    struct spinlock spinlock;
    struct block_session sessions[8];
    unsigned int blocksize;
    unsigned int blockcount;
    unsigned int limit;
    unsigned int busy;
    unsigned int idle;
    unsigned int since;
    unsigned int reads;
    unsigned int writes;
    unsigned int readbytes;
    unsigned int writebytes;
    unsigned int (*startsession)(struct block_session *session);

};

struct block_session *block_getsession(struct block_interface *interface);
void block_session_done(struct block_interface *interface, struct block_session *session);
void block_registerinterface(struct block_interface *interface);
void block_unregisterinterface(struct block_interface *interface);
void block_initinterface(struct block_interface *interface, unsigned int blocksize, unsigned int (*startsession)(struct block_session *session));
