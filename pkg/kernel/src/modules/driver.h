struct base_driver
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

struct base_driver *base_getdriver(unsigned int index);
void base_registerdriver(struct base_driver *driver);
void base_unregisterdriver(struct base_driver *driver);
void base_attachdevice(unsigned int type, unsigned int id);
void base_detachdevice(unsigned int type, unsigned int id);
void base_initdriver(struct base_driver *driver, char *name, void (*init)(unsigned int id), unsigned int (*match)(unsigned int type, unsigned int id), void (*reset)(unsigned int id), void (*attach)(unsigned int id), void (*detach)(unsigned int id));
