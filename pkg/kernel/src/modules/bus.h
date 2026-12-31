struct bus
{

    struct list_item item;
    unsigned int type;
    char *name;
    void (*setup)(void);
    unsigned int (*next)(unsigned int id);

};

struct bus *bus_get(unsigned int index);
void bus_register(struct bus *bus);
void bus_unregister(struct bus *bus);
void bus_init(struct bus *bus, unsigned int type, char *name, void (*setup)(void), unsigned int (*next)(unsigned int id));
