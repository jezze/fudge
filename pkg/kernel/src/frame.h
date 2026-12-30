#define FRAME_SIZE                      0x1000
#define FRAME_NONE                      0xFFFFFFFF

unsigned long frame_getaddress(unsigned int frame);
unsigned int frame_getfree(void);
unsigned int frame_walk(unsigned int frame, unsigned int steps);
unsigned int frame_append(unsigned int last);
void frame_release(unsigned int first, unsigned int last, unsigned int count);
unsigned int frame_gather(unsigned int first, unsigned int count);
void frame_addmemory(unsigned long address, unsigned long size);
void frame_setup(unsigned long start, unsigned long end);
