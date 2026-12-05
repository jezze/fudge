#define CONFIG_DATASIZE                 (MESSAGE_SIZE + 1)
#define CONFIG_NODES                    128
#define CONFIG_DOCUMENTS                2

unsigned int config_store(void *data, unsigned int count);
char *config_getstring(char *path);
unsigned int config_getdecimal(char *path);
