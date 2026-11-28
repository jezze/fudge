#define JOB_COMMANDS                    8
#define JOB_PATHS                       16
#define JOB_OPTIONS                     16
#define JOB_STRINGSSIZE                 4096
#define JOB_ERRORSIZE                   128
#define JOB_ROUTES                      (PIPE_ROUTES - 2)

struct job_route
{

    unsigned int event;
    unsigned int to;
    unsigned int stage;

};

struct job_command
{

    char *program;
    char *paths[JOB_PATHS];
    unsigned int npaths;
    char *keys[JOB_OPTIONS];
    char *values[JOB_OPTIONS];
    unsigned int noptions;
    struct job_route routes[JOB_ROUTES];
    unsigned int nroutes;
    unsigned int side;
    unsigned int target;

};

struct job
{

    struct job_command commands[JOB_COMMANDS];
    unsigned int ncommands;
    unsigned int background;
    unsigned int output;
    char strings[JOB_STRINGSSIZE];
    unsigned int nstrings;
    char error[JOB_ERRORSIZE];

};

unsigned int job_spawn(struct job *job, unsigned int ichannel, char *bindir);
void job_run(struct job *job, unsigned int ichannel, char *pwd);
void job_abort(struct job *job, unsigned int ichannel);
void job_detach(struct job *job);
unsigned int job_exist(struct job *job, unsigned int target);
unsigned int job_exit(struct job *job, unsigned int target);
void job_kill(struct job *job, unsigned int ichannel, unsigned int target);
void job_sendfirst(struct job *job, unsigned int ichannel, unsigned int event, unsigned int count, void *buffer);
void job_sendall(struct job *job, unsigned int ichannel, unsigned int event, unsigned int count, void *buffer);
unsigned int job_count(struct job *job);
