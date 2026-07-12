#ifndef TYPES_H
#define TYPES_H

typedef unsigned int   uint;
typedef unsigned short ushort;
typedef unsigned char  uchar;

typedef unsigned char uint8;
typedef unsigned short uint16;
typedef unsigned int  uint32;
typedef unsigned long uint64;

typedef uint64 pde_t;

typedef enum {
    CMD_NONE, CMD_GETPID, CMD_GETPPID, CMD_UPTIME, CMD_PROC_COUNT,
} shm_cmd_t;

struct shm_channel {
    // User → Kernel
    volatile uint8 u_ready;
    volatile uint8 u_ack;

    // Kernel → User
    volatile uint8 k_ready;
    volatile uint8 k_ack;

    volatile uint64 u_data;
    volatile uint64 k_data;

    volatile shm_cmd_t cmd;
    volatile uint64    arg;
    volatile uint64    result;
};

#endif // TYPES_H
