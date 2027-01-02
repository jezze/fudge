void *page_alloc(void);
void *page_allocrow(unsigned int count);
void *page_address(unsigned int page);
void *page_state(unsigned int target);
unsigned int page_number(void *data);
unsigned int page_hand(void *data, unsigned int target);
