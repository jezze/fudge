struct touch_interface
{

    struct resource resource;

};

void touch_notifyframe(struct touch_interface *interface, struct message_touchframe *frame);
void touch_registerinterface(struct touch_interface *interface);
void touch_unregisterinterface(struct touch_interface *interface);
void touch_initinterface(struct touch_interface *interface);
