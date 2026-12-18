#define JS_NODES                        131072
#define JS_OBJECTS                      32768
#define JS_PROPERTIES                   65536
#define JS_HIDDENSIZE                   (JS_PROPERTIES / 8)
#define JS_STRINGSIZE                   0x80000
#define JS_REALS                        4096
#define JS_CANVASOPS                    4096
#define JS_CANVAS_BEGINPATH             1
#define JS_CANVAS_MOVETO                2
#define JS_CANVAS_LINETO                3
#define JS_CANVAS_ARC                   4
#define JS_CANVAS_CLOSEPATH             5
#define JS_CANVAS_FILL                  6
#define JS_CANVAS_STROKE                7
#define JS_CANVAS_FILLRECT              8
#define JS_CANVAS_STROKERECT            9
#define JS_CANVAS_CLEARRECT             10
#define JS_CANVAS_TEXT                  11
#define JS_INTERNS                      65536
#define JS_LISTENERS                    1024
#define JS_OBSERVATIONS                 64
#define JS_NATIVES                      640
#define JS_TIMERS                       256
#define JS_PROMISES                     4096
#define JS_REACTIONS                    4096
#define JS_JOBS                         1024
#define JS_SCRIPTS                      256
#define JS_MODULES                      512
#define JS_SCRATCH                      8192
#define JS_TEXTSIZE                     4096
#define JS_REGEXNEST                    4
#define JS_CLONES                       4096
#define JS_TYPEDS                       9
#define JS_MEDIA                        HTML_NODES
#define JS_UNDEFINED                    0
#define JS_NULL                         1
#define JS_BOOLEAN                      2
#define JS_NUMBER                       3
#define JS_STRING                       4
#define JS_OBJECT                       5

struct js_rect
{

    int x;
    int y;
    int w;
    int h;

};

struct js_canvasop
{

    unsigned int node;
    unsigned int op;
    unsigned int color;
    unsigned int text;
    double a[6];

};

struct js_value
{

    unsigned int type;
    int number;
    double real;

};

struct js_node
{

    unsigned short type;
    unsigned short op;
    unsigned int a;
    unsigned int b;
    unsigned int c;
    unsigned int next;
    int value;

};

struct js_object
{

    unsigned int kind;
    unsigned int property;
    unsigned int parent;
    unsigned int data;

};

struct js_property
{

    unsigned int name;
    unsigned int next;
    struct js_value value;

};

struct js_listener
{

    unsigned int node;
    unsigned int type;
    unsigned int function;
    unsigned int flags;
    unsigned int signal;

};

struct js_observation
{

    unsigned int observer;
    unsigned int node;
    unsigned int flags;
    unsigned int filter;

};

struct js_request
{

    char *url;
    char *method;
    char *body;
    unsigned int count;
    char *type;

};

struct js_response
{

    char *data;
    unsigned int count;
    unsigned int status;

};

struct js_promise
{

    unsigned int state;
    struct js_value result;
    unsigned int reactions;
    unsigned int values;
    unsigned int remaining;

};

struct js_reaction
{

    unsigned int kind;
    unsigned int fulfilled;
    unsigned int rejected;
    unsigned int derived;
    unsigned int index;
    unsigned int next;

};

struct js_job
{

    unsigned int kind;
    unsigned int reaction;
    unsigned int source;
    struct js_value value;

};

struct js_module
{

    unsigned int url;
    unsigned int scope;
    unsigned int namespace;
    unsigned int state;

};

struct js_engine
{

    struct html_document *document;
    struct js_node nodes[JS_NODES];
    struct js_object objects[JS_OBJECTS];
    struct js_property properties[JS_PROPERTIES];
    char strings[JS_STRINGSIZE];
    unsigned int interns[JS_INTERNS];
    struct js_listener listeners[JS_LISTENERS];
    struct js_observation observations[JS_OBSERVATIONS];
    unsigned short elements[HTML_NODES];
    unsigned int natives[JS_NATIVES];
    unsigned int timers[JS_TIMERS];
    unsigned int timerids[JS_TIMERS];
    double timerdue[JS_TIMERS];
    double timerrepeat[JS_TIMERS];
    double timerend[JS_TIMERS];
    unsigned int timeruser[JS_TIMERS];
    struct js_promise promises[JS_PROMISES];
    struct js_reaction reactions[JS_REACTIONS];
    struct js_job jobs[JS_JOBS];
    unsigned int promisecount;
    unsigned int reactioncount;
    unsigned int jobfirst;
    unsigned int jobcount;
    unsigned int promiseprototype;
    unsigned int scripts[JS_SCRIPTS];
    unsigned int scriptcount;
    struct js_module modules[JS_MODULES];
    unsigned int modulecount;
    unsigned int importmap;
    unsigned int timernext;
    unsigned int timerid;
    unsigned int intimer;
    struct js_value scratch[JS_SCRATCH];
    unsigned int scratchbusy;
    struct regexp regexes[JS_REGEXNEST];
    unsigned int regexcount;
    unsigned int cloneoriginals[JS_CLONES];
    unsigned int clonecopies[JS_CLONES];
    unsigned int clonecount;
    char text[JS_TEXTSIZE];
    unsigned int timercount;
    unsigned int nodecount;
    unsigned int objectcount;
    unsigned int propertycount;
    unsigned int builtinproperties;
    unsigned int newtarget;
    unsigned int evalscope;
    unsigned int focusnode;
    unsigned char hidden[JS_HIDDENSIZE];
    unsigned int stringcount;
    unsigned int interncount;
    unsigned int listenercount;
    unsigned int observationcount;
    unsigned int customs;
    unsigned int customcount;
    unsigned int global;
    unsigned int documentobject;
    unsigned int storage;
    unsigned int date;
    unsigned int dark;
    unsigned int reload;
    unsigned int locationhref;
    unsigned int steps;
    unsigned int depth;
    unsigned int generator;
    unsigned int generatorstop;
    unsigned int suspended;
    unsigned int seed;
    unsigned int typed[JS_TYPEDS];
    unsigned int arraybuffer;
    unsigned int symbolcount;
    unsigned int label;
    double now;
    double reals[JS_REALS];
    struct js_canvasop canvasops[JS_CANVASOPS];
    unsigned int canvasopcount;
    unsigned int realcount;
    double ticks;
    void (*measure)(unsigned int node, struct js_rect *rect);
    unsigned int (*computed)(unsigned int node, char *property, char *out, unsigned int size);
    void (*load)(struct js_request *request, struct js_response *response);
    unsigned int constructing;
    unsigned int throwing;
    struct js_value thrown;
    unsigned int changed;
    unsigned int script;
    unsigned int cookielines;
    unsigned int posturl;
    unsigned int postbody;
    unsigned int parsed;
    unsigned int viewwidth;
    unsigned int viewheight;
    int scrolly;
    unsigned int scrollrequest;
    unsigned int written[JS_SCRIPTS];
    unsigned int writtencount;
    unsigned int writer;
    unsigned int writeafter;
    unsigned int errors;

};

void js_reset(struct js_engine *js, struct html_document *document, unsigned int dark, unsigned int unixtime);
void js_setview(struct js_engine *js, unsigned int width, unsigned int height, void (*measure)(unsigned int node, struct js_rect *rect), unsigned int (*computed)(unsigned int node, char *property, char *out, unsigned int size));
void js_setloader(struct js_engine *js, void (*load)(struct js_request *request, struct js_response *response));
void js_run(struct js_engine *js, char *source, unsigned int count);
void js_runmodule(struct js_engine *js, char *url, char *source, unsigned int count);
void js_setimportmap(struct js_engine *js, char *text, unsigned int count);
void js_dispatch(struct js_engine *js, unsigned int node, char *type);
void js_setscroll(struct js_engine *js, int y, unsigned int notify);
unsigned int js_click(struct js_engine *js, unsigned int node);
void js_runtimers(struct js_engine *js);
void js_setlocation(struct js_engine *js, char *url);
void js_navigation(struct js_engine *js, struct js_request *request);
void js_setcookie(struct js_engine *js, char *cookie);
void js_setnavigator(struct js_engine *js, char *agent, unsigned int cookies);
char *js_getcookie(struct js_engine *js);
