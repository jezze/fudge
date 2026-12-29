#define MOUSE_BUTTONS                   8

struct mouse_point
{

    unsigned int x;
    unsigned int y;
    unsigned int positionx;
    unsigned int positiony;

};

struct mouse_button
{

    unsigned int count;
    struct mouse_point press;
    struct mouse_point release;

};

struct mouse_state
{

    struct mouse_point point;
    unsigned int z;
    struct mouse_button buttons[MOUSE_BUTTONS];

};
