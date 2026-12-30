struct base_bus
{

    struct list_item item;
    unsigned int type;
    char *name;
    void (*setup)(void);
    unsigned int (*next)(unsigned int id);

};

struct base_bus *base_getbus(unsigned int index);
void base_registerbus(struct base_bus *bus);
void base_unregisterbus(struct base_bus *bus);
void base_initbus(struct base_bus *bus, unsigned int type, char *name, void (*setup)(void), unsigned int (*next)(unsigned int id));
