#define MQ_NODE_OBJECT                  1
#define MQ_NODE_ARRAY                   2
#define MQ_NODE_SCALAR                  3
#define MQ_NONE                         0xFFFFFFFF
#define MQ_DEPTH                        16

struct mq_node
{

    unsigned int type;
    unsigned int parent;
    unsigned int index;
    unsigned int key;
    unsigned int keylength;
    unsigned int start;
    unsigned int length;
    unsigned int quoted;
    unsigned int next;

};

struct mq_document
{

    char *data;
    unsigned int count;
    struct mq_node *nodes;
    unsigned int maxnodes;
    unsigned int nnodes;

};

struct mq_text
{

    char *start;
    unsigned int length;

};

struct mq_text mq_maketext(char *string);
struct mq_text mq_gettext(struct mq_document *document, unsigned int id);
struct mq_text mq_getraw(struct mq_document *document, unsigned int id);
struct mq_text mq_getkey(struct mq_document *document, unsigned int id);
unsigned int mq_matchtext(struct mq_text a, struct mq_text b);
unsigned int mq_istyped(struct mq_document *document, unsigned int id, unsigned int type);
unsigned int mq_findchild(struct mq_document *document, unsigned int parent, struct mq_text key);
unsigned int mq_getchild(struct mq_document *document, unsigned int parent, unsigned int index);
unsigned int mq_find(struct mq_document *document, char *path);
unsigned int mq_parse(struct mq_document *document);
void mq_terminate(struct mq_document *document);
