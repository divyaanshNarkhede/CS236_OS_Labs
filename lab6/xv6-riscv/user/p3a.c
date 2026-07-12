#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char* argv[])
{
    int MAGIC_NUM = 42;
    if (argc > 1) MAGIC_NUM = atoi(argv[1]);

    struct shm_channel* ch = (struct shm_channel*)kmap();
    if ((uint64)ch == -1) {
        printf("kmap failed\n");
        exit(1);
    }

    ch->u_ready = 0;
    ch->u_data = MAGIC_NUM;
    ch->u_ready = 1;

    while (ch->u_ack == 0);

    ch->u_ack = 0;
    ch->k_ready = 0;

    printf("Kernel responded: %d\n", (int)ch->k_data);
    if (ch->k_data != MAGIC_NUM) {
        printf("Unexpected response from kernel\n");
        exit(1);
    }

    exit(0);
}
