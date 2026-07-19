#ifndef CLIENT_H
#define CLIENT_H

#include <netinet/in.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <errno.h>
#include <stddef.h>
#include <poll.h>
#include "proto.h"

typedef int8_t       i8;
typedef int16_t     i16;
typedef int32_t     i32;
typedef int64_t     i64;

typedef uint8_t      u8;
typedef uint16_t    u16;
typedef uint32_t    u32;
typedef uint64_t    u64;

#define KiB(n) ((u64)(n) << 10)
#define MiB(n) ((u64)(n) << 20)

/* buffer group */
typedef struct {
    char ip_str[INET_ADDRSTRLEN];
    char wlcm_mes[WLCM_MSGLEN + 1];
    char stdin_input[KiB(1)];
    char output_mes[KiB(2)];
    char server_rec_buf[KiB(1)];
} client_store;

#endif /* CLIENT_H */
