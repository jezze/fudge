#define ENTRY_NONE                      0
#define ENTRY_STATIC                    1
#define ENTRY_DYNAMIC                   2
#define SYSTEM_LEASEPATHSIZE            64

unsigned int system_run(unsigned int target, char *fmt, ...);
unsigned int system_runv(unsigned int target, char *fmt, void **args);
unsigned int system_feed(void *input, unsigned int inputcount, void *output, unsigned int outputcount, char *fmt, ...);
unsigned int system_feedv(void *input, unsigned int inputcount, void *output, unsigned int outputcount, char *fmt, void **args);
unsigned int system_leasepath(char *out, unsigned int size, char *device);
char *system_address(char *device, char *value, char *key, char *out, unsigned int size);
unsigned int system_unixtime(char *service);
unsigned int system_resolve(char *domain, char *address, unsigned int size);
