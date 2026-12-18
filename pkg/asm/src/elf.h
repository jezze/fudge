#define ELF_FILENAMESIZE                256

void elf_init(void);
void elf_setfile(char *name, unsigned int length);
unsigned int elf_layout(void);
void elf_finish(void);
