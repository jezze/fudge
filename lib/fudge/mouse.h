#define MOUSE_BUTTONS                   8

struct mouse_button
{

    unsigned int count;
    unsigned int x;
    unsigned int y;
    unsigned int positionx;
    unsigned int positiony;

};

struct mouse_state
{

    unsigned int x;
    unsigned int y;
    unsigned int z;
    unsigned int positionx;
    unsigned int positiony;
    struct mouse_button buttons[MOUSE_BUTTONS];

};
