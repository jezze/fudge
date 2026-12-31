struct mouse_interface
{

    struct node node;
    struct mouse_state *state;
    struct mouse_state local;

};

unsigned int mouse_getbuttons(struct mouse_interface *interface);
void mouse_notifymove(struct mouse_interface *interface, char relx, char rely);
void mouse_notifyposition(struct mouse_interface *interface, unsigned short x, unsigned short y);
void mouse_notifyscroll(struct mouse_interface *interface, char relz);
void mouse_notifybuttons(struct mouse_interface *interface, unsigned int buttons);
void mouse_registerinterface(struct mouse_interface *interface);
void mouse_unregisterinterface(struct mouse_interface *interface);
void mouse_initinterface(struct mouse_interface *interface);
