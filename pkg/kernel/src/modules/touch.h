struct touch_contact
{

    unsigned int id;
    unsigned int x;
    unsigned int y;

};

struct touch_frame
{

    unsigned int xmax;
    unsigned int ymax;
    unsigned int time;
    unsigned int count;
    unsigned int button;
    struct touch_contact contacts[TOUCH_FINGERS];

};

struct touch_interface
{

    struct node node;
    struct touch_state *state;
    struct touch_state local;
    unsigned int ids[TOUCH_FINGERS];

};

void touch_notifyframe(struct touch_interface *interface, struct touch_frame *frame);
void touch_registerinterface(struct touch_interface *interface);
void touch_unregisterinterface(struct touch_interface *interface);
void touch_initinterface(struct touch_interface *interface);
