struct unit
{

    struct node node;
    struct service service;
    struct list interfaces;

};

void unit_addinterface(struct unit *unit, struct node *interface);
void unit_removeinterface(struct unit *unit, struct node *interface);
struct node *unit_findinterface(struct unit *unit, unsigned int index);
void unit_register(struct unit *unit);
void unit_unregister(struct unit *unit);
void unit_init(struct unit *unit, char *name);
