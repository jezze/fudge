struct ethernet_interface
{

    struct node node;
    struct ethernet_state *state;
    unsigned int (*send)(struct ethernet_interface *interface, void *buffer, unsigned int count);

};

void ethernet_notifydata(struct ethernet_interface *interface, void *buffer, unsigned int count);
void ethernet_setconnected(struct ethernet_interface *interface, unsigned int connected);
void ethernet_registerinterface(struct ethernet_interface *interface);
void ethernet_unregisterinterface(struct ethernet_interface *interface);
void ethernet_initinterface(struct ethernet_interface *interface, unsigned int (*send)(struct ethernet_interface *interface, void *buffer, unsigned int count));
