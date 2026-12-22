#include <fudge.h>
#include <abi.h>

static void onmain(struct message *message)
{

    system_run(0, "sh initrd:data/sh/modules.sh");
    system_run(0, "sh initrd:data/sh/services.sh");
    system_run(0, "sh initrd:data/sh/modules-arch.sh");
    system_run(0, "sh initrd:data/sh/init.sh");

}

void init(void)
{

    channel_bind(MESSAGE_TYPE_MAIN, onmain);

}

