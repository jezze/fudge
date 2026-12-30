#define MEMSRV_FILES                    1024
#define MEMSRV_FILESIZE                 0x02000000
#define MEMSRV_PAGESIZE                 0x1000
#define MEMSRV_NAMESIZE                 32

struct memsrv_usage
{

    unsigned int total;
    unsigned int free;

};

unsigned long memsrv_getpage(struct mmap_entry *entry, unsigned long vaddress);
unsigned long memsrv_getbase(unsigned int target, unsigned int id);
unsigned long memsrv_locate(unsigned int target, unsigned int id);
unsigned int memsrv_create(unsigned int size, unsigned int growsdown);
unsigned int memsrv_write(unsigned int id, void *buffer, unsigned int count, unsigned int offset);
unsigned int memsrv_copy(unsigned int target, unsigned int source, unsigned int count, unsigned int toffset, unsigned int soffset);
void memsrv_getusage(struct memsrv_usage *usage);
void memsrv_untask(struct mmap_header *header);
void memsrv_addmemory(unsigned long address, unsigned long size);
void memsrv_setup(unsigned long start, unsigned long end, void (*unmap)(unsigned long vaddress, unsigned int size));
