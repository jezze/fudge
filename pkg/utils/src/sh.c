#include <fudge.h>
#include <abi.h>

#define SCRIPTSIZE                      0x4000
#define TOKEN_END                       1
#define TOKEN_WORD                      2
#define TOKEN_OPTION                    3
#define TOKEN_PIPE                      4
#define TOKEN_ERROR                     5
#define TOKEN_BACKGROUND                6
#define TOKEN_INPUT                     7
#define TOKEN_OUTPUT                    8
#define TOKEN_APPEND                    9
#define TOKEN_DUP                       10
#define NUM_EVENTS                      75

static struct job job;
static char script[SCRIPTSIZE];
static unsigned int scriptcount;
static unsigned int output;
static unsigned int running;
static unsigned int interrupts;
static unsigned int exiting;
static unsigned int inputopen;

struct parser
{

    char *data;
    unsigned int count;
    unsigned int offset;

};

static unsigned int isspecialchar(char c)
{

    switch (c)
    {

    case ' ':
    case '\t':
    case '|':
    case ';':
    case '&':
    case '<':
    case '>':
    case '\n':
        return 1;

    }

    return 0;

}

static unsigned int isoptionname(struct job *job, unsigned int start)
{

    unsigned int i;

    for (i = start; job->strings[i]; i++)
    {

        if (!((job->strings[i] >= 'a' && job->strings[i] <= 'z') || (job->strings[i] >= '0' && job->strings[i] <= '9') || job->strings[i] == '-'))
            return 0;

    }

    return 1;

}

static unsigned int seterror(struct job *job, char *fmt, char *arg)
{

    unsigned int count = cstring_write_fmt(job->error, JOB_ERRORSIZE - 1, 0, fmt, arg);

    job->error[count] = '\0';

    return 0;

}

static char *expandoption(struct job *job, struct job_command *command, char *word)
{

    char names[JOB_ERRORSIZE];
    unsigned int matches = config_findoption(command->program, word, names, JOB_ERRORSIZE);
    unsigned int length = cstring_length(names);

    if (matches != 1 || job->nstrings + length >= JOB_STRINGSSIZE)
    {

        unsigned int count;

        if (matches > 1)
            count = cstring_write_fmt(job->error, JOB_ERRORSIZE - 1, 0, "Ambiguous option for %s: -%s could be %s", command->program, word, names);
        else if (!matches)
            count = cstring_write_fmt(job->error, JOB_ERRORSIZE - 1, 0, "Unknown option for %s: -%s", command->program, word);
        else
            count = cstring_write_fmt(job->error, JOB_ERRORSIZE - 1, 0, "Syntax error: Line too long");

        job->error[count] = '\0';

    }

    else
    {

        char *name = job->strings + job->nstrings;

        job->nstrings += buffer_write(job->strings, JOB_STRINGSSIZE, names, length + 1, job->nstrings);

        return name;

    }

    return 0;

}

static void addchar(struct job *job, char c)
{

    if (job->nstrings < JOB_STRINGSSIZE)
        job->strings[job->nstrings++] = c;

}

static unsigned int readtoken(struct job *job, struct parser *parser, char **word)
{

    while (parser->offset < parser->count && (parser->data[parser->offset] == ' ' || parser->data[parser->offset] == '\t'))
        parser->offset++;

    if (parser->offset < parser->count)
    {

        unsigned int type = TOKEN_WORD;
        unsigned int start;

        switch (parser->data[parser->offset])
        {

        case '|':
            parser->offset++;

            return TOKEN_PIPE;

        case ';':
        case '\n':
            parser->offset++;

            return TOKEN_END;

        case '&':
            parser->offset++;

            return TOKEN_BACKGROUND;

        case '<':
            parser->offset++;

            return TOKEN_INPUT;

        case '>':
            parser->offset++;

            if (parser->offset < parser->count && parser->data[parser->offset] == '>')
            {

                parser->offset++;

                return TOKEN_APPEND;

            }

            if (parser->offset < parser->count && parser->data[parser->offset] == '&')
            {

                parser->offset++;

                return TOKEN_DUP;

            }

            return TOKEN_OUTPUT;

        case '#':
            while (parser->offset < parser->count && parser->data[parser->offset] != '\n')
                parser->offset++;

            parser->offset++;

            return TOKEN_END;

        case '-':
            parser->offset++;

            type = TOKEN_OPTION;

            break;

        }

        start = job->nstrings;
        *word = job->strings + job->nstrings;

        while (parser->offset < parser->count && !isspecialchar(parser->data[parser->offset]))
        {

            char c = parser->data[parser->offset++];

            if (c == '"' || c == '\'')
            {

                while (parser->offset < parser->count && parser->data[parser->offset] != c)
                    addchar(job, parser->data[parser->offset++]);

                if (parser->offset >= parser->count)
                {

                    seterror(job, "Syntax error: Unterminated quote", 0);

                    return TOKEN_ERROR;

                }

                parser->offset++;

            }

            else
            {

                addchar(job, c);

            }

        }

        if (job->nstrings < JOB_STRINGSSIZE)
        {

            addchar(job, '\0');

            if (type != TOKEN_OPTION || cstring_length(*word))
            {

                if (type != TOKEN_OPTION || isoptionname(job, start))
                {

                    return type;

                }

                else
                {

                    seterror(job, "Syntax error: Option names are lowercase letters, digits and dashes: -%s", job->strings + start);

                    return TOKEN_ERROR;

                }

            }

            else
            {

                seterror(job, "Syntax error: Expected option name after -", 0);

                return TOKEN_ERROR;

            }

        }

        else
        {

            seterror(job, "Syntax error: Line too long", 0);

            return TOKEN_ERROR;

        }

    }

    return TOKEN_END;

}

static unsigned int readpath(struct job *job, struct parser *parser, char **word, char *redirect)
{

    switch (readtoken(job, parser, word))
    {

    case TOKEN_WORD:
        return 1;

    case TOKEN_ERROR:
        return 0;

    }

    return seterror(job, "Syntax error: Expected path after %s", redirect);

}

static struct {char *name; unsigned int event;} events[NUM_EVENTS] = {
    {"main", MESSAGE_TYPE_MAIN},
    {"term", MESSAGE_TYPE_TERM},
    {"interrupt", MESSAGE_TYPE_INTERRUPT},
    {"path", MESSAGE_TYPE_PATH},
    {"data", MESSAGE_TYPE_DATA},
    {"notify", MESSAGE_TYPE_NOTIFY},
    {"status", MESSAGE_TYPE_STATUS},
    {"link", MESSAGE_TYPE_LINK},
    {"unlink", MESSAGE_TYPE_UNLINK},
    {"info", MESSAGE_TYPE_INFO},
    {"queryrequest", MESSAGE_TYPE_QUERYREQUEST},
    {"queryresponse", MESSAGE_TYPE_QUERYRESPONSE},
    {"ready", MESSAGE_TYPE_READY},
    {"pipe", MESSAGE_TYPE_PIPE},
    {"keypress", MESSAGE_TYPE_KEYPRESS},
    {"keyrelease", MESSAGE_TYPE_KEYRELEASE},
    {"mousemove", MESSAGE_TYPE_MOUSEMOVE},
    {"mouseposition", MESSAGE_TYPE_MOUSEPOSITION},
    {"touchframe", MESSAGE_TYPE_TOUCHFRAME},
    {"mousescroll", MESSAGE_TYPE_MOUSESCROLL},
    {"mousepress", MESSAGE_TYPE_MOUSEPRESS},
    {"mouserelease", MESSAGE_TYPE_MOUSERELEASE},
    {"consoledata", MESSAGE_TYPE_CONSOLEDATA},
    {"timertick", MESSAGE_TYPE_TIMERTICK},
    {"videocmap", MESSAGE_TYPE_VIDEOCMAP},
    {"videoconf", MESSAGE_TYPE_VIDEOCONF},
    {"videoinfo", MESSAGE_TYPE_VIDEOINFO},
    {"videomoderequest", MESSAGE_TYPE_VIDEOMODEREQUEST},
    {"videomoderesponse", MESSAGE_TYPE_VIDEOMODERESPONSE},
    {"blockinfo", MESSAGE_TYPE_BLOCKINFO},
    {"blockreadrequest", MESSAGE_TYPE_BLOCKREADREQUEST},
    {"blockreadresponse", MESSAGE_TYPE_BLOCKREADRESPONSE},
    {"blockwriterequest", MESSAGE_TYPE_BLOCKWRITEREQUEST},
    {"blockwriteresponse", MESSAGE_TYPE_BLOCKWRITERESPONSE},
    {"clockinfo", MESSAGE_TYPE_CLOCKINFO},
    {"ethernetinfo", MESSAGE_TYPE_ETHERNETINFO},
    {"loginfo", MESSAGE_TYPE_LOGINFO},
    {"audioconf", MESSAGE_TYPE_AUDIOCONF},
    {"audioinfo", MESSAGE_TYPE_AUDIOINFO},
    {"walkrequest", MESSAGE_TYPE_WALKREQUEST},
    {"walkresponse", MESSAGE_TYPE_WALKRESPONSE},
    {"readrequest", MESSAGE_TYPE_READREQUEST},
    {"writerequest", MESSAGE_TYPE_WRITEREQUEST},
    {"writeresponse", MESSAGE_TYPE_WRITERESPONSE},
    {"statrequest", MESSAGE_TYPE_STATREQUEST},
    {"statresponse", MESSAGE_TYPE_STATRESPONSE},
    {"maprequest", MESSAGE_TYPE_MAPREQUEST},
    {"mapresponse", MESSAGE_TYPE_MAPRESPONSE},
    {"createrequest", MESSAGE_TYPE_CREATEREQUEST},
    {"createresponse", MESSAGE_TYPE_CREATERESPONSE},
    {"removerequest", MESSAGE_TYPE_REMOVEREQUEST},
    {"removeresponse", MESSAGE_TYPE_REMOVERESPONSE},
    {"mmaprequest", MESSAGE_TYPE_MMAPREQUEST},
    {"mmapresponse", MESSAGE_TYPE_MMAPRESPONSE},
    {"munmaprequest", MESSAGE_TYPE_MUNMAPREQUEST},
    {"munmapresponse", MESSAGE_TYPE_MUNMAPRESPONSE},
    {"wmunmap", MESSAGE_TYPE_WMUNMAP},
    {"wmgrab", MESSAGE_TYPE_WMGRAB},
    {"wmungrab", MESSAGE_TYPE_WMUNGRAB},
    {"wmkeypress", MESSAGE_TYPE_WMKEYPRESS},
    {"wmkeyrelease", MESSAGE_TYPE_WMKEYRELEASE},
    {"wmrenderfile", MESSAGE_TYPE_WMRENDERFILE},
    {"wmflush", MESSAGE_TYPE_WMFLUSH},
    {"wmevent", MESSAGE_TYPE_WMEVENT},
    {"wmack", MESSAGE_TYPE_WMACK},
    {"wmread", MESSAGE_TYPE_WMREAD},
    {"wmtext", MESSAGE_TYPE_WMTEXT},
    {"config", MESSAGE_TYPE_CONFIG},
    {"wmcursor", MESSAGE_TYPE_WMCURSOR},
    {"wmselect", MESSAGE_TYPE_WMSELECT},
    {"wmfocus", MESSAGE_TYPE_WMFOCUS},
    {"wmcopy", MESSAGE_TYPE_WMCOPY},
    {"wmcut", MESSAGE_TYPE_WMCUT},
    {"wmpaste", MESSAGE_TYPE_WMPASTE},
    {"change", MESSAGE_TYPE_CHANGE}
};

static unsigned int findevent(char *word)
{

    unsigned int event = 0;
    unsigned int i;

    for (i = 0; i < NUM_EVENTS; i++)
    {

        if (cstring_match(word, events[i].name))
            return events[i].event;

    }

    for (i = 0; word[i]; i++)
    {

        if (word[i] < '0' || word[i] > '9')
            return 0;

        event = event * 10 + word[i] - '0';

    }

    return (i && event < 256) ? event : 0;

}

static char *addnumber(struct job *job, unsigned int value)
{

    char *number = job->strings + job->nstrings;

    job->nstrings += cstring_write_fmt(number, JOB_STRINGSSIZE - job->nstrings, 0, "%u\\0", &value);

    return number;

}

static unsigned int addroute(struct job *job, struct job_command *command, unsigned int event, unsigned int to, unsigned int stage)
{

    if (command->nroutes < JOB_ROUTES)
    {

        struct job_route *route;
        unsigned int i;

        for (i = 0; i < command->nroutes; i++)
        {

            if (command->routes[i].event == event)
                return seterror(job, "Syntax error: Event redirected twice", 0);

        }

        route = &command->routes[command->nroutes++];
        route->event = event;
        route->to = to;
        route->stage = stage;

        return 1;

    }

    return seterror(job, "Syntax error: Too many redirects", 0);

}

static struct job_command *addinput(struct job *job, struct job_command *command, char *path, unsigned int event)
{

    unsigned int i;
    unsigned int j;

    for (i = job->ncommands; i > 0; i--)
        buffer_copy(&job->commands[i], &job->commands[i - 1], sizeof (struct job_command));

    job->ncommands++;

    for (i = 1; i < job->ncommands; i++)
    {

        struct job_command *shifted = &job->commands[i];

        if (shifted->side)
            shifted->side++;

        for (j = 0; j < shifted->nroutes; j++)
        {

            if (shifted->routes[j].stage)
                shifted->routes[j].stage++;

        }

    }

    buffer_clear(&job->commands[0], sizeof (struct job_command));

    job->commands[0].paths[0] = path;
    job->commands[0].npaths = 1;

    job->commands[0].program = "play";
    job->commands[0].keys[0] = "event";
    job->commands[0].values[0] = addnumber(job, event);
    job->commands[0].noptions = 1;

    addroute(job, &job->commands[0], event, event, 2);

    return command + 1;

}

static unsigned int addrecord(struct job *job, struct job_command *command, char *path, char *mode, unsigned int event)
{

    struct job_command *record = &job->commands[job->ncommands++];

    record->program = "write";
    record->paths[0] = path;
    record->npaths = 1;
    record->keys[0] = mode;
    record->values[0] = "1";
    record->keys[1] = "event";
    record->values[1] = addnumber(job, event);
    record->noptions = 2;
    record->side = (command - job->commands) + 1;

    return addroute(job, command, event, event, job->ncommands);

}

static unsigned int parse(struct job *job, struct parser *parser)
{

    struct job_command *command = 0;
    unsigned int event = MESSAGE_TYPE_DATA;

    for (;;)
    {

        char *word = 0;
        char *value = 0;
        unsigned int token = readtoken(job, parser, &word);

        switch (token)
        {

        case TOKEN_WORD:
            if (command && parser->offset < parser->count && (parser->data[parser->offset] == '<' || parser->data[parser->offset] == '>'))
            {

                unsigned int found = findevent(word);

                if (found)
                {

                    event = found;

                    break;

                }

            }

            if (command)
            {

                if (command->npaths >= JOB_PATHS)
                    return seterror(job, "Syntax error: Too many arguments", 0);

                command->paths[command->npaths++] = word;

            }

            else
            {

                if (job->ncommands >= JOB_COMMANDS)
                    return seterror(job, "Syntax error: Too many commands in pipeline", 0);

                command = &job->commands[job->ncommands++];
                command->program = word;

            }

            break;

        case TOKEN_OPTION:
            if (!command)
                return seterror(job, "Syntax error: Expected command before option", 0);

            word = expandoption(job, command, word);

            if (!word)
                return 0;

            if (cstring_match(word, "help"))
            {

                command->help = 1;

                break;

            }

            if (command->noptions >= JOB_OPTIONS)
                return seterror(job, "Syntax error: Too many options", 0);

            switch (readtoken(job, parser, &value))
            {

            case TOKEN_WORD:
                if (buffer_findbyte(value, cstring_length(value), '"') < cstring_length(value))
                    return seterror(job, "Syntax error: Option values can not contain \": -%s", word);

                command->keys[command->noptions] = word;
                command->values[command->noptions] = value;
                command->noptions++;

                break;

            case TOKEN_ERROR:
                return 0;

            default:
                return seterror(job, "Syntax error: Expected value after -%s", word);

            }

            break;

        case TOKEN_PIPE:
            if (!command)
                return seterror(job, "Syntax error: Expected command before |", 0);

            command = 0;

            break;

        case TOKEN_END:
            if (job->ncommands && !command)
                return seterror(job, "Syntax error: Expected command after |", 0);

            return 1;

        case TOKEN_BACKGROUND:
            if (!command)
                return seterror(job, "Syntax error: Expected command before &", 0);

            job->background = 1;

            return 1;

        case TOKEN_INPUT:
            if (!command)
                return seterror(job, "Syntax error: Expected command before <", 0);

            if (command != &job->commands[0])
                return seterror(job, "Syntax error: < only works on the first command", 0);

            if (job->ncommands >= JOB_COMMANDS)
                return seterror(job, "Syntax error: Too many commands in pipeline", 0);

            if (!readpath(job, parser, &word, "<"))
                return 0;

            command = addinput(job, command, word, event);
            event = MESSAGE_TYPE_DATA;

            break;

        case TOKEN_OUTPUT:
        case TOKEN_APPEND:
            if (!command)
                return seterror(job, "Syntax error: Expected command before > or >>", 0);

            if (job->ncommands >= JOB_COMMANDS)
                return seterror(job, "Syntax error: Too many commands in pipeline", 0);

            if (!readpath(job, parser, &word, (token == TOKEN_APPEND) ? ">>" : ">"))
                return 0;

            if (!addrecord(job, command, word, (token == TOKEN_APPEND) ? "append" : "create", event))
                return 0;

            event = MESSAGE_TYPE_DATA;

            break;

        case TOKEN_DUP:
            if (!command)
                return seterror(job, "Syntax error: Expected command before >&", 0);

            if (!readpath(job, parser, &word, ">&"))
                return 0;

            if (!findevent(word))
                return seterror(job, "Syntax error: Unknown event %s", word);

            if (!addroute(job, command, event, findevent(word), 0))
                return 0;

            event = MESSAGE_TYPE_DATA;

            break;

        case TOKEN_ERROR:
            return 0;

        }

    }

}

static unsigned int showhelp(struct job *job)
{

    unsigned int shown = 0;
    unsigned int i;

    for (i = 0; i < job->ncommands; i++)
    {

        if (job->commands[i].help)
        {

            char text[MESSAGE_SIZE];

            channel_send(output, MESSAGE_TYPE_DATA, config_writeusage(job->commands[i].program, text, MESSAGE_SIZE), text);

            shown++;

        }

    }

    return shown;

}

static void run(void)
{

    struct parser parser;

    parser.data = script;
    parser.offset = 0;

    while (parser.offset < scriptcount && !interrupts && !exiting)
    {

        parser.count = scriptcount;

        buffer_clear(&job, sizeof (struct job));

        if (!parse(&job, &parser))
        {

            channel_notify(output, MESSAGE_NOTIFY_ERROR, "%s\n", job.error);

            return;

        }

        if (!job.ncommands || showhelp(&job))
            continue;

        if (!job_spawn(&job))
        {

            channel_notify(output, MESSAGE_NOTIFY_ERROR, "%s\n", job.error);
            job_abort(&job);

            continue;

        }

        if (job.background)
            job.output = channel_lookup("log");

        job_run(&job);

        if (!inputopen || job.background)
            job_sendfirst(&job, MESSAGE_TYPE_TERM, 0, 0);

        if (job.background)
            job_detach(&job);

        while (job_count(&job))
        {

            if (!channel_wait(MESSAGE_FLAG_BLOCK))
            {

                job_sendall(&job, MESSAGE_TYPE_INTERRUPT, 0, 0);

                return;

            }

        }

    }

}

static void append(void *data, unsigned int count)
{

    scriptcount += buffer_write(script, SCRIPTSIZE - 1, data, count, scriptcount);

}

static void sendconsole(unsigned char *data, unsigned int count)
{

    struct message_consoledata consoledata;

    consoledata.count = buffer_write(consoledata.data, MESSAGE_CONSOLESIZE, data, count, 0);

    job_sendfirst(&job, MESSAGE_TYPE_CONSOLEDATA, sizeof (struct message_consoledata), &consoledata);

}

static void onconsoledata(struct message *message)
{

    struct message_consoledata *consoledata = message_validate(MESSAGE_TYPE_CONSOLEDATA, message->data, message->length);

    if (consoledata)
    {

        unsigned int start = 0;
        unsigned int i;

        for (i = 0; i < consoledata->count; i++)
        {

            if (consoledata->data[i] != 0x03)
                continue;

            if (i > start)
                sendconsole(consoledata->data + start, i - start);

            if (interrupts++)
                job_kill(&job);
            else
                job_sendall(&job, MESSAGE_TYPE_INTERRUPT, 0, 0);

            start = i + 1;

        }

        if (i > start)
            sendconsole(consoledata->data + start, i - start);

    }

}

static void ondata(struct message *message)
{

    if (job_exist(&job, message->source))
        channel_forward(output, MESSAGE_TYPE_DATA, message);
    else if (running)
        job_sendfirst(&job, MESSAGE_TYPE_DATA, message->length, message->data);
    else
        append(message->data, message->length);

}

static void onnotify(struct message *message)
{

    if (job_exist(&job, message->source))
        channel_forward(output, MESSAGE_TYPE_NOTIFY, message);

}

static void onmain(struct message *message)
{

    output = message->source;

}

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (path)
    {

        if (path->id)
        {

            char data[MESSAGE_SIZE];
            unsigned int offset;
            unsigned int count;

            for (offset = 0; (count = fs_read(path->target, path->id, data, MESSAGE_SIZE, offset)); offset += count)
                append(data, count);

            append("\n", 1);

        }

        else
        {

            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path->path);

        }

    }

}

static void onstatus(struct message *message)
{

    struct message_status *status = message_validate(MESSAGE_TYPE_STATUS, message->data, message->length);

    if (status && job_exit(&job, message->source, status->code) && status->code == MESSAGE_STATUS_EXIT)
    {

        exiting = 1;

        channel_setstatus(MESSAGE_STATUS_EXIT);

    }

}

static void onterm(struct message *message)
{

    if (!running)
    {

        running = 1;
        inputopen = config_getdecimal("input");

        run();

        if (config_getdecimal("export"))
            fs_sendpwd(output, fs_getpwd());

    }

    else
    {

        if (message->source == output)
        {

            inputopen = 0;

            job_sendfirst(&job, MESSAGE_TYPE_TERM, 0, 0);

        }

    }

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_CONSOLEDATA, onconsoledata);
    channel_bind(MESSAGE_TYPE_DATA, ondata);
    channel_bind(MESSAGE_TYPE_MAIN, onmain);
    channel_bind(MESSAGE_TYPE_NOTIFY, onnotify);
    channel_bind(MESSAGE_TYPE_PATH, onpath);
    channel_bind(MESSAGE_TYPE_STATUS, onstatus);
    channel_bind(MESSAGE_TYPE_TERM, onterm);

}

