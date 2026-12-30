#define UNIT_NAMESIZE                   32

struct unit
{

    struct node node;
    struct list interfaces;
    char name[UNIT_NAMESIZE];

};

void unit_addinterface(struct unit *unit, struct node *interface);
void unit_removeinterface(struct unit *unit, struct node *interface);
struct node *unit_findinterface(struct unit *unit, unsigned int index);
struct unit *unit_find(char *name, unsigned int length);
struct unit *unit_get(unsigned int index);
void unit_register(struct unit *unit, char *name);
void unit_unregister(struct unit *unit);
