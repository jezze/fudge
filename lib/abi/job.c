#include <fudge.h>
#include "call.h"
#include "channel.h"
#include "config.h"
#include "fs.h"
#include "job.h"

static unsigned int find(struct job *job, unsigned int target)
{

    unsigned int i;

    for (i = 0; i < job->ncommands; i++)
    {

        if (job->commands[i].target == target)
            return i;

    }

    return job->ncommands;

}

static unsigned int linearprev(struct job *job, unsigned int index)
{

    while (index > 0)
    {

        index--;

        if (!job->commands[index].side)
            return job->commands[index].target;

    }

    return 0;

}

static unsigned int linearnext(struct job *job, unsigned int index)
{

    for (index++; index < job->ncommands; index++)
    {

        if (!job->commands[index].side)
            return job->commands[index].target;

    }

    return 0;

}

static struct message_route *findroute(struct message_pipe *pipe, unsigned int event)
{

    unsigned int i;

    for (i = 0; i < pipe->nroutes; i++)
    {

        if (pipe->routes[i].event == event)
            return &pipe->routes[i];

    }

    return 0;

}

static unsigned int hasflag(struct job_command *command, char *key)
{

    unsigned int i;

    for (i = 0; i < command->noptions; i++)
    {

        if (cstring_match(command->keys[i], key))
            return 1;

    }

    return 0;

}

static unsigned int writeflag(char *data, unsigned int count, char *key, char *value)
{

    return cstring_write_fmt(data, MESSAGE_SIZE, count, "    %s \"%s\"\n", key, value);

}

static void sendflags(struct job_command *command, char *pwd)
{

    char data[MESSAGE_SIZE];
    unsigned int count = cstring_write_fmt(data, MESSAGE_SIZE, 0, "{\n");
    unsigned int i;

    for (i = 0; i < command->noptions; i++)
        count += writeflag(data, count, command->keys[i], command->values[i]);

    if (!hasflag(command, "pwd"))
        count += writeflag(data, count, "pwd", pwd);

    count += cstring_write_fmt(data, MESSAGE_SIZE, count, "}\n");

    channel_send(command->target, MESSAGE_TYPE_CONFIG, count, data);

}

static void addroute(struct message_pipe *pipe, unsigned int event, unsigned int to, unsigned int target)
{

    if (!findroute(pipe, event))
    {

        struct message_route *route = &pipe->routes[pipe->nroutes++];

        route->event = event;
        route->to = to;
        route->target = target;

    }

}

static void addterm(struct message_pipe *pipe, unsigned int target, unsigned int to)
{

    struct message_route *term;
    unsigned int i;

    for (i = 0; i < pipe->nterms; i++)
    {

        if (pipe->terms[i].target == target && pipe->terms[i].to == to)
            return;

    }

    if (!target || pipe->nterms >= PIPE_ROUTES)
        return;

    term = &pipe->terms[pipe->nterms++];
    term->event = MESSAGE_TYPE_TERM;
    term->to = to;
    term->target = target;

}

static unsigned int sink(struct job *job, unsigned int to, unsigned int next)
{

    return (!next && to == MESSAGE_TYPE_DATA) ? job->output : next;

}

static void setpipe(struct job *job, unsigned int index, struct message_pipe *pipe)
{

    struct job_command *command = &job->commands[index];
    unsigned int next = (command->side) ? 0 : linearnext(job, index);
    struct message_route *term;
    unsigned int i;

    buffer_clear(pipe, sizeof (struct message_pipe));

    pipe->prev = (command->side) ? job->commands[command->side - 1].target : linearprev(job, index);

    for (i = 0; i < command->nroutes; i++)
    {

        struct job_route *route = &command->routes[i];

        addroute(pipe, route->event, route->to, (route->stage) ? job->commands[route->stage - 1].target : ((route->to == MESSAGE_TYPE_ERROR) ? job->output : sink(job, route->to, next)));

    }

    addroute(pipe, MESSAGE_TYPE_DATA, MESSAGE_TYPE_DATA, sink(job, MESSAGE_TYPE_DATA, next));
    addroute(pipe, MESSAGE_TYPE_ERROR, MESSAGE_TYPE_ERROR, job->output);

    term = findroute(pipe, MESSAGE_TYPE_TERM);

    if (term)
        addterm(pipe, term->target, term->to);

    addterm(pipe, next, MESSAGE_TYPE_TERM);

    for (i = 0; i < command->nroutes; i++)
    {

        if (command->routes[i].stage)
            addterm(pipe, job->commands[command->routes[i].stage - 1].target, MESSAGE_TYPE_TERM);

    }

}

/* a line with an option its program does not take is refused before anything starts */
static unsigned int checkoptions(struct job *job)
{

    unsigned int i;

    for (i = 0; i < job->ncommands; i++)
    {

        struct job_command *command = &job->commands[i];
        unsigned int j;

        for (j = 0; j < command->noptions; j++)
        {

            if (!config_isoption(command->program, command->keys[j]))
            {

                cstring_write_fmt(job->error, JOB_ERRORSIZE, 0, "Unknown option for %s: -%s\\0", command->program, command->keys[j]);

                return 0;

            }

        }

    }

    return 1;

}

unsigned int job_spawn(struct job *job, char *bindir)
{

    unsigned int i;

    if (!checkoptions(job))
        return 0;

    for (i = 0; i < job->ncommands; i++)
    {

        struct job_command *command = &job->commands[i];

        command->target = fs_spawn_relative(command->program, bindir);

        if (!command->target)
            command->target = fs_spawn(command->program);

        if (!command->target)
        {

            cstring_write_fmt(job->error, JOB_ERRORSIZE, 0, "Command not found: %s\\0", command->program);

            return 0;

        }

    }

    return job->ncommands;

}

void job_run(struct job *job, char *pwd)
{

    unsigned int i;

    for (i = job->ncommands; i > 0; i--)
    {

        struct job_command *command = &job->commands[i - 1];
        struct message_pipe pipe;
        unsigned int j;

        setpipe(job, i - 1, &pipe);
        config_load(command->target, command->program);
        sendflags(command, pwd);

        channel_send(command->target, MESSAGE_TYPE_PIPE, sizeof (struct message_pipe), &pipe);
        channel_send(command->target, MESSAGE_TYPE_MAIN, 0, 0);

        for (j = 0; j < command->npaths; j++)
        {

            char absolute[1024];
            unsigned int length = fs_absolute(absolute, 1024, pwd, command->paths[j]);

            if (length)
                channel_sendpath(command->target, absolute);

        }

    }

}

void job_abort(struct job *job)
{

    unsigned int i;

    for (i = 0; i < job->ncommands; i++)
    {

        struct job_command *command = &job->commands[i];

        if (command->target)
            channel_send(command->target, MESSAGE_TYPE_TERM, 0, 0);

    }

}

void job_detach(struct job *job)
{

    unsigned int i;

    for (i = 0; i < job->ncommands; i++)
        job->commands[i].target = 0;

}

unsigned int job_exist(struct job *job, unsigned int target)
{

    return (find(job, target) < job->ncommands) ? target : 0;

}

unsigned int job_exit(struct job *job, unsigned int target)
{

    unsigned int index = find(job, target);

    if (index < job->ncommands)
    {

        job->commands[index].target = 0;

        return 1;

    }

    return 0;

}

void job_kill(struct job *job, unsigned int target)
{

    unsigned int i;

    for (i = 0; i < job->ncommands; i++)
    {

        struct job_command *command = &job->commands[i];

        if (command->target && call_kill(command->target) != MESSAGE_OK)
        {

            channel_send_fmt(target, MESSAGE_TYPE_ERROR, "Killed: %s\n", command->program);

            command->target = 0;

        }

    }

}

void job_sendfirst(struct job *job, unsigned int event, unsigned int count, void *buffer)
{

    unsigned int i;

    for (i = 0; i < job->ncommands; i++)
    {

        struct job_command *command = &job->commands[i];

        if (command->target)
        {

            channel_send(command->target, event, count, buffer);

            break;

        }

    }

}

void job_sendall(struct job *job, unsigned int event, unsigned int count, void *buffer)
{

    unsigned int i;

    for (i = 0; i < job->ncommands; i++)
    {

        struct job_command *command = &job->commands[i];

        if (command->target)
            channel_send(command->target, event, count, buffer);

    }

}

unsigned int job_count(struct job *job)
{

    unsigned int count = 0;
    unsigned int i;

    for (i = 0; i < job->ncommands; i++)
    {

        if (job->commands[i].target)
            count++;

    }

    return count;

}

