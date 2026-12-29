#include <fudge.h>
#include <abi.h>

static void onmain(struct message *message)
{

    volatile struct board_entry *board = (struct board_entry *)BOARD_VBASE;

    board[0].number = 0;

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

