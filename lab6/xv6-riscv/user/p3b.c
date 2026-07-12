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

    // ----- GETPID -----

    ch->cmd = CMD_GETPID;
    ch->u_ready = 1;

    while (ch->u_ack == 0);

    printf("PID: %d\n", (int)ch->result);

    ch->u_ack = 0;
    ch->k_ready = 0;

    // ----- GETPPID -----

    ch->cmd = CMD_GETPPID;
    ch->u_ready = 1;

    while (ch->u_ack == 0);

    printf("PPID: %d\n", (int)ch->result);

    ch->u_ack = 0;
    ch->k_ready = 0;

    // ----- UPTIME -----

    ch->cmd = CMD_UPTIME;
    ch->u_ready = 1;

    while (ch->u_ack == 0);

    printf("Uptime: %d\n", (int)ch->result);

    ch->u_ack = 0;
    ch->k_ready = 0;

    exit(0);
}
