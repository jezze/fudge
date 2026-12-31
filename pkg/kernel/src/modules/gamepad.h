struct gamepad_frame
{

    struct gamepad_stick sticks[GAMEPAD_STICKS];
    unsigned int triggers[GAMEPAD_TRIGGERS];
    unsigned int directions;
    unsigned int buttons;

};

struct gamepad_interface
{

    struct node node;
    struct gamepad_state *state;
    struct gamepad_state local;
    struct gamepad_frame frame;

};

void gamepad_notifyframe(struct gamepad_interface *interface, struct gamepad_frame *frame);
void gamepad_registerinterface(struct gamepad_interface *interface);
void gamepad_unregisterinterface(struct gamepad_interface *interface);
void gamepad_initinterface(struct gamepad_interface *interface);
