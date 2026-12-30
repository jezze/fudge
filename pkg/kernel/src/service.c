#include <fudge.h>
#include "service.h"

static struct list services;

unsigned int service_find(char *name, unsigned int length)
{

    struct list_item *item;
    unsigned int inode = 0;

    spinlock_acquire(&services.spinlock);

    for (item = services.head; item && !inode; item = item->next)
    {

        struct service *service = item->data;

        if (length < SERVICE_NAMESIZE && !service->name[length] && buffer_match(service->name, name, length))
            inode = service->inode;

    }

    spinlock_release(&services.spinlock);

    return inode;

}

struct service *service_get(unsigned int index)
{

    struct list_item *item = list_get(&services, index);

    return (item) ? item->data : 0;

}

unsigned int service_count(void)
{

    return services.count;

}

void service_register(struct service *service, unsigned int inode)
{

    if (inode)
    {

        service->inode = inode;

        list_add(&services, &service->item);

    }

}

void service_unregister(struct service *service)
{

    if (service->inode)
    {

        list_remove(&services, &service->item);

        service->inode = 0;

    }

}

void service_init(struct service *service, char *name)
{

    list_inititem(&service->item, service);
    buffer_clear(service->name, SERVICE_NAMESIZE);
    buffer_copy(service->name, name, cstring_length_zero(name));

}

