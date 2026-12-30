#define GAMEPAD_STICKS                  2
#define GAMEPAD_TRIGGERS                2
#define GAMEPAD_DIRECTIONS              4
#define GAMEPAD_BUTTONS                 16
#define GAMEPAD_STICK_LEFT              0
#define GAMEPAD_STICK_RIGHT             1
#define GAMEPAD_STICK_MAX               32767
#define GAMEPAD_TRIGGER_MAX             65535
#define GAMEPAD_UP                      0
#define GAMEPAD_DOWN                    1
#define GAMEPAD_LEFT                    2
#define GAMEPAD_RIGHT                   3

struct gamepad_stick
{

    int x;
    int y;

};

struct gamepad_state
{

    struct gamepad_stick sticks[GAMEPAD_STICKS];
    unsigned int triggers[GAMEPAD_TRIGGERS];
    unsigned int directions[GAMEPAD_DIRECTIONS];
    unsigned int buttons[GAMEPAD_BUTTONS];

};
