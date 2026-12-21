#include <fudge.h>
#include <kernel.h>
#include "audio.h"

static struct unit unit;

static unsigned int oninfo(struct audio_interface *interface, unsigned int source)
{

    if (interface->rate)
    {

        struct message_audioinfo audioinfo;

        audioinfo.rate = interface->rate;
        audioinfo.channels = interface->channels;
        audioinfo.bits = interface->bits;
        audioinfo.queued = interface->getqueued();

        return kernel_place(interface->resource.inode, source, MESSAGE_TYPE_AUDIOINFO, sizeof (struct message_audioinfo), &audioinfo);

    }

    return MESSAGE_FAILED;

}

static unsigned int onaudioconf(struct audio_interface *interface, unsigned int source, unsigned int count, void *data)
{

    struct message_audioconf *audioconf = message_validate(MESSAGE_TYPE_AUDIOCONF, data, count);

    if (interface->setformat && audioconf)
    {

        if (interface->setformat(audioconf->rate, audioconf->channels, audioconf->bits))
        {

            kernel_notify(&interface->resource, MESSAGE_TYPE_CHANGE, 0, 0);

            return MESSAGE_OK;

        }

    }

    return MESSAGE_FAILED;

}

static unsigned int ondata(struct audio_interface *interface, unsigned int source, unsigned int count, void *data)
{

    if (interface->write)
    {

        return (interface->write(data, count)) ? MESSAGE_OK : MESSAGE_RETRY;

    }

    return MESSAGE_FAILED;

}

static unsigned int operands_place(unsigned int target, struct message *message)
{

    struct resource *resource = pool_getnoderesource(target);

    if (resource)
    {

        struct audio_interface *interface = resource->data;

        switch (message->type)
        {

        case MESSAGE_TYPE_LINK:
            return kernel_linknode(resource, message->source);

        case MESSAGE_TYPE_UNLINK:
            return kernel_unlinknode(resource, message->source);

        case MESSAGE_TYPE_INFO:
            return oninfo(interface, message->source);

        case MESSAGE_TYPE_AUDIOCONF:
            return onaudioconf(interface, message->source, message->length, message->data);

        case MESSAGE_TYPE_DATA:
            return ondata(interface, message->source, message->length, message->data);

        }

    }

    return MESSAGE_FAILED;

}

void audio_registerinterface(struct audio_interface *interface)
{

    resource_register(&interface->resource);
    unit_notify(&unit);

}

void audio_unregisterinterface(struct audio_interface *interface)
{

    resource_unregister(&interface->resource);
    unit_notify(&unit);

}

void audio_initinterface(struct audio_interface *interface, unsigned int (*setformat)(unsigned int rate, unsigned int channels, unsigned int bits), unsigned int (*write)(void *buffer, unsigned int count), unsigned int (*getqueued)(void))
{

    resource_init(&interface->resource, RESOURCE_AUDIOINTERFACE, interface, operands_place);

    interface->setformat = setformat;
    interface->write = write;
    interface->getqueued = getqueued;

}

void module_init(void)
{

    unit_init(&unit, RESOURCE_AUDIOINTERFACE, "audio");

}

void module_register(void)
{

    unit_register(&unit);

}

void module_unregister(void)
{

    unit_unregister(&unit);

}

