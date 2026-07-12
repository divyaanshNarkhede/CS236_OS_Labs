#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
    struct shm_channel* ch = (struct shm_channel*)kmap();
    if ((uint64)ch == -1) {
        printf("kmap failed\n");
        exit(1);
    }

    // ----- PROC_COUNT -----

    ch->cmd = CMD_PROC_COUNT;
    ch->u_ready = 1;

    while(ch->u_ack == 0);

    printf("No of Processes: %d\n", (int)ch->result);

    ch->u_ack = 0;
    ch->k_ready = 0;

    exit(0);
}
