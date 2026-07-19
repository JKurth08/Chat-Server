#ifndef SERVER_H
#define SERVER_H

#include <netinet/in.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <errno.h>
#include <stddef.h>
#include <unistd.h>
#include <poll.h>
#include "proto.h"
#include "Arena.h"   

#define BACKLOG         10  /* length of queue */
#define MAX_CLIENTS     10

#define GLOBAL_ARENA    (sizeof(client) * (MAX_CLIENTS + 1))   
#define MESSAGE_ARENA   KiB(4)

/* buffer group */
typedef struct {
    char ip_str[INET_ADDRSTRLEN];
    char client_name[NAME_LEN];
    char client_input[KiB(1)];
    char broadcast[NAME_LEN + KiB(1) + 8];  
} server_store;

typedef struct {
    char    addr[INET_ADDRSTRLEN];
    u16     port;
} socket_addr;

typedef struct msg_node {
    struct msg_node* next;
    u64  len;
    char text[];        
} msg_node;

typedef struct {
    memory_arena*   arena;  
    msg_node*       head;  
    msg_node*       tail;  
    u64             count; 
} messages;

/* storage buffer for client info */
typedef struct {
    char            name[NAME_LEN];
    socket_addr     address;
    messages        messages;
} client;

void init_client(client* cl);

i8 store_message(messages* m, const char* text, size_t len);

void drop_client(struct pollfd* fds, client* cl, int* nfds, int i);

#endif /* SERVER_H */
