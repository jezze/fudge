#include <fudge.h>
#include <kernel.h>
#include "audio.h"

static struct unit unit;

static unsigned int oninfo(struct audio_interface *interface, struct message *message)
{

    if (interface->rate)
    {

        struct message_audioinfo audioinfo;

        audioinfo.rate = interface->rate;
        audioinfo.channels = interface->channels;
        audioinfo.bits = interface->bits;
        audioinfo.queued = interface->getqueued();

        return node_place(interface->node.inode, message->source, MESSAGE_TYPE_AUDIOINFO, sizeof (struct message_audioinfo), &audioinfo);

    }

    return MESSAGE_FAILED;

}

static unsigned int onaudioconf(struct audio_interface *interface, struct message *message)
{

    struct message_audioconf *audioconf = message_validate(message);

    if (interface->setformat && audioconf)
    {

        if (interface->setformat(audioconf->rate, audioconf->channels, audioconf->bits))
        {

            node_notify(&interface->node, MESSAGE_TYPE_CHANGE, 0, 0);

            return MESSAGE_OK;

        }

    }

    return MESSAGE_FAILED;

}

static unsigned int ondata(struct audio_interface *interface, struct message *message)
{

    if (interface->write)
    {

        return (interface->write(message->data, message->length)) ? MESSAGE_OK : MESSAGE_RETRY;

    }

    return MESSAGE_FAILED;

}

static unsigned int operands_place(unsigned int target, struct message *message)
{

    struct node *node = node_get(target);

    if (node)
    {

        switch (message->type)
        {

        case MESSAGE_TYPE_INFO:
            return oninfo(node->data, message);

        case MESSAGE_TYPE_AUDIOCONF:
            return onaudioconf(node->data, message);

        case MESSAGE_TYPE_DATA:
            return ondata(node->data, message);

        }

    }

    return node_placelink(target, message);

}

void audio_registerinterface(struct audio_interface *interface)
{

    unit_addinterface(&unit, &interface->node);

}

void audio_unregisterinterface(struct audio_interface *interface)
{

    unit_removeinterface(&unit, &interface->node);

}

void audio_initinterface(struct audio_interface *interface, unsigned int (*setformat)(unsigned int rate, unsigned int channels, unsigned int bits), unsigned int (*write)(void *buffer, unsigned int count), unsigned int (*getqueued)(void))
{

    node_init(&interface->node, NODE_INTERFACE, interface, operands_place);

    interface->setformat = setformat;
    interface->write = write;
    interface->getqueued = getqueued;

}

void module_init(void)
{

    unit_init(&unit, "audio");

}

void module_register(void)
{

    unit_register(&unit);

}

void module_unregister(void)
{

    unit_unregister(&unit);

}

