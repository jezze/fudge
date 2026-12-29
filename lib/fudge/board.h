#define BOARD_SIZE                      512
#define BOARD_PAGES                     64
#define BOARD_VBASE                     0xA0000000

struct board_entry
{

    unsigned int number;
    unsigned int page;

};
