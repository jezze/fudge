void board_raise(unsigned int inode);
void board_setstate(unsigned int inode, void *state);
void *board_reserve(void);
void board_unreserve(void *state);
void board_setup(unsigned long address);
