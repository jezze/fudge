#include <fudge.h>
#include "resource.h"
#include "mmap.h"
#include "service.h"
#include "mailbox.h"
#include "task.h"
#include "core.h"
#include "pool.h"
#include "board.h"
#include <cpu.h>
#include <arch.h>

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

void board_raise(unsigned int inode)
{

    board[inode % BOARD_SIZE].number++;

}

void *board_reserve(struct resource *resource)
{

    unsigned int page;

    spinlock_acquire(&spinlock);

    for (page = 1; page < BOARD_PAGES && used[page]; page++);

    if (page < BOARD_PAGES)
        used[page] = 1;

    spinlock_release(&spinlock);

    if (page == BOARD_PAGES)
        return 0;

    buffer_clear(getdata(page), PAGE_SIZE);

    board[pool_attachnode(resource) % BOARD_SIZE].page = page;

    return getdata(page);

}

void board_unreserve(unsigned int inode)
{

    unsigned int page = board[inode % BOARD_SIZE].page;

    board[inode % BOARD_SIZE].page = 0;
    used[page] = 0;

}

void board_setup(unsigned long address)
{

    spinlock_init(&spinlock);

    board = (struct board_entry *)address;

    buffer_clear(board, PAGE_SIZE);
    arch_kmap(address, BOARD_VBASE, BOARD_PAGES * PAGE_SIZE, MMAP_FLAG_GLOBAL | MMAP_FLAG_USERMODE);

}

