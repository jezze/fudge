#define TOUCH_FINGERS                   5

struct touch_point
{

    unsigned int x;
    unsigned int y;
    unsigned int time;

};

struct touch_finger
{

    unsigned int count;
    struct touch_point down;
    struct touch_point point;

};

struct touch_state
{

    unsigned int xmax;
    unsigned int ymax;
    unsigned int button;
    struct touch_finger fingers[TOUCH_FINGERS];

};
