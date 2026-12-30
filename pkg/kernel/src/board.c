#include <fudge.h>
#include "node.h"
#include "link.h"
#include "service.h"
#include "mailbox.h"
#include "task.h"
#include "core.h"
#include "pool.h"
#include "board.h"

#if POOL_NODES != BOARD_SIZE
#error "The board needs one number for every node"
#endif

static struct board_entry *board;
static unsigned int used[BOARD_PAGES];
static struct spinlock spinlock;

static void *getdata(unsigned int page)
{

    return (void *)((unsigned long)board + (unsigned long)page * PAGE_SIZE);

}

void board_raise(struct node *node)
{

    spinlock_acquire(&spinlock);

    board[node->inode % BOARD_SIZE].number++;

    spinlock_release(&spinlock);
    link_wake(node);

}

void *board_alloc(struct node *node)
{

    unsigned int page;

    spinlock_acquire(&spinlock);

    for (page = 1; page < BOARD_PAGES && used[page]; page++);

    if (page < BOARD_PAGES)
        used[page] = 1;

    spinlock_release(&spinlock);

    if (page < BOARD_PAGES)
    {

        buffer_clear(getdata(page), PAGE_SIZE);

        board[node_attach(node) % BOARD_SIZE].page = page;

        return getdata(page);

    }

    return 0;

}

void board_free(struct node *node)
{

    struct board_entry *entry = &board[node->inode % BOARD_SIZE];
    unsigned int page = entry->page;

    entry->page = 0;
    used[page] = 0;

}

void board_setup(unsigned long address)
{

    spinlock_init(&spinlock);

    board = (struct board_entry *)address;

    buffer_clear(board, PAGE_SIZE);

}

