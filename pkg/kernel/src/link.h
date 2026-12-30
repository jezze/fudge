unsigned int link_exists(struct node *node, unsigned int source);
unsigned int link_place(unsigned int target, struct message *message);
void link_notify(struct node *node, unsigned int event, unsigned int count, void *data);
void link_wake(struct node *node);
void link_clear(struct node *node);
void link_setup(void);
