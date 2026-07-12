#ifndef _SHM_H_
#define _SHM_H_

#include "types.h"

struct shmseg
{
    int valid;
    uint64 kva;
    int refcnt;
};

static struct shmseg shm;

#endif
