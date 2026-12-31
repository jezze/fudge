struct driver
{

    struct list_item item;
    char *name;
    unsigned int type;
    unsigned int id;
    unsigned int (*match)(unsigned int type, unsigned int id);
    void (*init)(unsigned int id);
    void (*reset)(unsigned int id);
    void (*attach)(unsigned int id);
    void (*detach)(unsigned int id);

};

struct driver *driver_get(unsigned int index);
void driver_register(struct driver *driver);
void driver_unregister(struct driver *driver);
void driver_attachdevice(unsigned int type, unsigned int id);
void driver_detachdevice(unsigned int type, unsigned int id);
void driver_init(struct driver *driver, char *name, void (*init)(unsigned int id), unsigned int (*match)(unsigned int type, unsigned int id), void (*reset)(unsigned int id), void (*attach)(unsigned int id), void (*detach)(unsigned int id));
