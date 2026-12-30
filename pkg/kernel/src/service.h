#define SERVICE_NAMESIZE                32

struct service
{

    struct list_item item;
    char name[SERVICE_NAMESIZE];
    unsigned int inode;

};

unsigned int service_find(char *name, unsigned int length);
struct service *service_get(unsigned int index);
unsigned int service_count(void);
void service_register(struct service *service, unsigned int inode);
void service_unregister(struct service *service);
void service_init(struct service *service, char *name);
