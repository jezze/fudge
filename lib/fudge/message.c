#include "buffer.h"
#include "page.h"
#include "record.h"
#include "message.h"

static void *checksize(struct message *message, unsigned int size)
{

    return (message->length == size) ? message->data : 0;

}

static void *checkpayload(struct message *message, unsigned int size, unsigned int payload)
{

    return (message->length - size == payload) ? message->data : 0;

}

void message_init(struct message *message, unsigned int event, unsigned int source, unsigned int length, void *data)
{

    message->type = event;
    message->source = source;
    message->length = length;
    message->data = data;
    message->page = 0;

}

unsigned int message_isdata(unsigned int type)
{

    switch (type)
    {

    case MESSAGE_TYPE_DATA:
    case MESSAGE_TYPE_QUERYREQUEST:
    case MESSAGE_TYPE_QUERYRESPONSE:
    case MESSAGE_TYPE_VIDEOCMAP:
    case MESSAGE_TYPE_LOGINFO:
    case MESSAGE_TYPE_STATRESPONSE:
    case MESSAGE_TYPE_WMTEXT:
    case MESSAGE_TYPE_CONFIG:
        return 1;

    }

    return 0;

}

void *message_validate(struct message *message, unsigned int type)
{

    switch (type)
    {

    case MESSAGE_TYPE_PATH:
        if (message->length == sizeof (struct message_path))
        {

            struct message_path *path = message->data;

            return (buffer_findbyte(path->path, MESSAGE_PATHSIZE, '\0') < MESSAGE_PATHSIZE && (path->target || !path->parent) && (path->parent || !path->id)) ? message->data : 0;

        }

        return 0;

    case MESSAGE_TYPE_PWD:
        return (message->length && message->length <= MESSAGE_PATHSIZE && buffer_findbyte(message->data, message->length, '\0') < message->length) ? message->data : 0;

    case MESSAGE_TYPE_NOTIFY:
        if (message->length == sizeof (struct message_notify))
        {

            struct message_notify *notify = message->data;

            return (notify->level >= MESSAGE_NOTIFY_CRITICAL && notify->level <= MESSAGE_NOTIFY_INFO && buffer_findbyte(notify->text, MESSAGE_TEXTSIZE, '\0') < MESSAGE_TEXTSIZE) ? message->data : 0;

        }

        return 0;

    case MESSAGE_TYPE_WMFLUSH:
    case MESSAGE_TYPE_WMREAD:
        return checksize(message, sizeof (struct message_id));

    case MESSAGE_TYPE_WMCURSOR:
        return checksize(message, sizeof (struct message_wmcursor) + MESSAGE_IDSIZE);

    case MESSAGE_TYPE_WMSELECT:
        return checksize(message, sizeof (struct message_wmselect) + MESSAGE_IDSIZE);

    case MESSAGE_TYPE_CONSOLEDATA:
        if (message->length == sizeof (struct message_consoledata))
        {

            struct message_consoledata *consoledata = message->data;

            return (consoledata->count <= MESSAGE_CONSOLESIZE) ? message->data : 0;

        }

        return 0;

    case MESSAGE_TYPE_PIPE:
        return checksize(message, sizeof (struct message_pipe));

    case MESSAGE_TYPE_STATUS:
        return checksize(message, sizeof (struct message_status));

    case MESSAGE_TYPE_TASKEXIT:
        return checksize(message, sizeof (struct message_taskexit));

    case MESSAGE_TYPE_KEYPRESS:
        return checksize(message, sizeof (struct message_keypress));

    case MESSAGE_TYPE_KEYRELEASE:
        return checksize(message, sizeof (struct message_keyrelease));

    case MESSAGE_TYPE_MOUSEMOVE:
        return checksize(message, sizeof (struct message_mousemove));

    case MESSAGE_TYPE_MOUSEPOSITION:
        return checksize(message, sizeof (struct message_mouseposition));

    case MESSAGE_TYPE_TOUCHFRAME:
        return checksize(message, sizeof (struct message_touchframe));

    case MESSAGE_TYPE_MOUSESCROLL:
        return checksize(message, sizeof (struct message_mousescroll));

    case MESSAGE_TYPE_MOUSEPRESS:
        return checksize(message, sizeof (struct message_mousepress));

    case MESSAGE_TYPE_MOUSERELEASE:
        return checksize(message, sizeof (struct message_mouserelease));

    case MESSAGE_TYPE_TIMERTICK:
        return checksize(message, sizeof (struct message_timertick));

    case MESSAGE_TYPE_VIDEOCONF:
        return checksize(message, sizeof (struct message_videoconf));

    case MESSAGE_TYPE_VIDEOINFO:
        return checksize(message, sizeof (struct message_videoinfo));

    case MESSAGE_TYPE_VIDEOMODERESPONSE:
        return checksize(message, sizeof (struct message_videomodes));

    case MESSAGE_TYPE_BLOCKINFO:
        return checksize(message, sizeof (struct message_blockinfo));

    case MESSAGE_TYPE_BLOCKREADREQUEST:
        return checksize(message, sizeof (struct message_blockrequest));

    case MESSAGE_TYPE_BLOCKREADRESPONSE:
        return checksize(message, sizeof (struct message_blockresponse));

    case MESSAGE_TYPE_BLOCKWRITEREQUEST:
        return checksize(message, sizeof (struct message_blockrequest));

    case MESSAGE_TYPE_BLOCKWRITERESPONSE:
        return checksize(message, sizeof (struct message_blockresponse));

    case MESSAGE_TYPE_BATTERYINFO:
        return checksize(message, sizeof (struct message_batteryinfo));

    case MESSAGE_TYPE_CLOCKINFO:
        return checksize(message, sizeof (struct message_clockinfo));

    case MESSAGE_TYPE_ETHERNETINFO:
        return checksize(message, sizeof (struct message_ethernetinfo));

    case MESSAGE_TYPE_AUDIOCONF:
        return checksize(message, sizeof (struct message_audioconf));

    case MESSAGE_TYPE_AUDIOINFO:
        return checksize(message, sizeof (struct message_audioinfo));

    case MESSAGE_TYPE_VIDEOFLUSH:
        return checksize(message, sizeof (struct message_videoflush));

    case MESSAGE_TYPE_COREISOLATE:
    case MESSAGE_TYPE_CORERESTORE:
        return checksize(message, sizeof (struct message_core));

    case MESSAGE_TYPE_TIMERREQUEST:
        return checksize(message, sizeof (struct message_timerrequest));

    case MESSAGE_TYPE_TIMEREXPIRE:
        return checksize(message, sizeof (struct message_timerexpire));

    case MESSAGE_TYPE_TIMERINFO:
        return checksize(message, sizeof (struct message_timerinfo));

    case MESSAGE_TYPE_WALKRESPONSE:
        return checksize(message, sizeof (struct message_walkresponse));

    case MESSAGE_TYPE_READREQUEST:
        return checksize(message, sizeof (struct message_readrequest));

    case MESSAGE_TYPE_WRITERESPONSE:
        return checksize(message, sizeof (struct message_writeresponse));

    case MESSAGE_TYPE_STATREQUEST:
        return checksize(message, sizeof (struct message_statrequest));

    case MESSAGE_TYPE_MAPREQUEST:
        return checksize(message, sizeof (struct message_maprequest));

    case MESSAGE_TYPE_MAPRESPONSE:
        return checksize(message, sizeof (struct message_mapresponse));

    case MESSAGE_TYPE_CREATERESPONSE:
        return checksize(message, sizeof (struct message_createresponse));

    case MESSAGE_TYPE_REMOVEREQUEST:
        return checksize(message, sizeof (struct message_removerequest));

    case MESSAGE_TYPE_REMOVERESPONSE:
        return checksize(message, sizeof (struct message_removeresponse));

    case MESSAGE_TYPE_MMAPREQUEST:
        return checksize(message, sizeof (struct message_mmaprequest));

    case MESSAGE_TYPE_MMAPRESPONSE:
        return checksize(message, sizeof (struct message_mmapresponse));

    case MESSAGE_TYPE_MUNMAPREQUEST:
        return checksize(message, sizeof (struct message_munmaprequest));

    case MESSAGE_TYPE_MUNMAPRESPONSE:
        return checksize(message, sizeof (struct message_munmapresponse));

    case MESSAGE_TYPE_WMKEYPRESS:
        return checksize(message, sizeof (struct message_wmkeypress));

    case MESSAGE_TYPE_WMKEYRELEASE:
        return checksize(message, sizeof (struct message_wmkeyrelease));

    case MESSAGE_TYPE_CREATEREQUEST:
        if (message->length == sizeof (struct message_createrequest) + RECORD_NAMESIZE)
        {

            struct message_createrequest *request = message->data;

            return (request->count <= RECORD_NAMESIZE) ? message->data : 0;

        }

        return 0;

    case MESSAGE_TYPE_STATRESPONSE:
        if (message->length >= sizeof (struct message_statresponse))
        {

            struct message_statresponse *statresponse = message->data;

            return checkpayload(message, sizeof (struct message_statresponse), statresponse->count);

        }

        return 0;

    case MESSAGE_TYPE_WALKREQUEST:
        if (message->length == sizeof (struct message_walkrequest) + MESSAGE_PATHSIZE)
        {

            struct message_walkrequest *request = message->data;

            return (request->length <= MESSAGE_PATHSIZE) ? message->data : 0;

        }

        return 0;

    case MESSAGE_TYPE_WMEVENT:
        if (message->length == sizeof (struct message_wmevent) + MESSAGE_TEXTSIZE)
        {

            struct message_wmevent *wmevent = message->data;
            char *text = (char *)(wmevent + 1);

            return (wmevent->length && wmevent->length <= MESSAGE_TEXTSIZE && buffer_findbyte(text, wmevent->length, '\0') == wmevent->length - 1) ? message->data : 0;

        }

        return 0;

    case MESSAGE_TYPE_WRITEREQUEST:
        if (message->length == sizeof (struct message_writerequest))
        {

            struct message_writerequest *writerequest = message->data;

            return (writerequest->count <= PAGE_SIZE) ? message->data : 0;

        }

        return 0;

    case MESSAGE_TYPE_LOGINFO:
        if (message->length >= sizeof (struct message_loginfo))
        {

            struct message_loginfo *loginfo = message->data;

            return checkpayload(message, sizeof (struct message_loginfo), loginfo->count);

        }

        return 0;

    }

    return message->data;

}

