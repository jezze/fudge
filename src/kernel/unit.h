#define UNIT_NAMESIZE                   32

struct unit
{

    struct resource resource;
    char name[UNIT_NAMESIZE];
    unsigned int type;

};

void unit_notify(struct unit *unit);
void unit_register(struct unit *unit);
void unit_unregister(struct unit *unit);
void unit_init(struct unit *unit, unsigned int type, char *name);