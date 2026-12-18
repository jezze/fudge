#define CONFIG_DATASIZE                 (MESSAGE_SIZE + 1)
#define CONFIG_NODES                    256
#define CONFIG_DOCUMENTS                2
#define CONFIG_PATHSIZE                 128
#define CONFIG_STATEPATH                "mem:config-"
#define CONFIG_ROOTPATH                 "root:data/config/"

unsigned int config_store(void *data, unsigned int count);
char *config_getstring(char *path);
unsigned int config_getdecimal(char *path);
unsigned int config_findoption(char *program, char *prefix, char *out, unsigned int size);
unsigned int config_writeusage(char *program, char *out, unsigned int size);
unsigned int config_load(unsigned int target, char *program);
unsigned int config_spawn(char *path);
