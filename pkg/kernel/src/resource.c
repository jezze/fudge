#include <fudge.h>
#include "resource.h"

void resource_init(struct resource *resource, unsigned int type, void *data, unsigned int (*place)(unsigned int target, struct message *message))
{

    list_inititem(&resource->item, resource);
    list_init(&resource->links);

    resource->type = type;
    resource->data = data;
    resource->inode = 0;
    resource->place = place;

}

