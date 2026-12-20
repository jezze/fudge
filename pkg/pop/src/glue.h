unsigned int port_init(char *path, char *save);
void port_destroy(void);
char *glue_getoption(const char *name);
void glue_exit(int status) __attribute__((noreturn));
void glue_present(SDL_Surface *surface);
