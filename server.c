#include "server.h"
#include "Arena.h"

int main(void) {
    
    server_store buffers;

    /* socket - same as client */
    int sock = socket(AF_INET, SOCK_STREAM, 0);

    struct sockaddr_in local_addr;
    local_addr.sin_family = AF_INET;
    local_addr.sin_port = htons(PORT);
    local_addr.sin_addr.s_addr = INADDR_ANY;
    
    int connection = bind(sock, (struct sockaddr*)&local_addr, sizeof(local_addr));
    if (connection == -1) {
        printf("%s\n", strerror(errno)); 
        exit(1);
    } else {
        printf("connected: %d\n", PORT);
    }

    listen(sock, BACKLOG);
    
    struct pollfd fds[MAX_CLIENTS + 1];
    int nfds = 1;     
   
    fds[0].fd = sock;
    fds[0].events = POLLIN; 

    /* Global arena for client structures */
    memory_arena* server_arena = arena_create(GLOBAL_ARENA);
    
    client* cl = arena_alloc(server_arena, sizeof(client) * (MAX_CLIENTS + 1));
    if (!cl) {      /* if this fails your'e cooked */
        printf("failed to malloc\n");
        exit(1); 
    }

    #ifdef DEBUG
    print_arena_info(server_arena, 0);
    #endif     

    for (;;) {

        /* BLOCKING UNTIL CONNECTIONS */
        poll(fds, nfds, -1); 

        if (fds[0].revents & POLLIN) {
            struct sockaddr_in client_addr;
            socklen_t client_len = sizeof(client_addr);
            int client = accept(sock, (struct sockaddr*)&client_addr, &client_len);
            if (client == -1) {
                perror("accept");
            }
            else {
                inet_ntop(AF_INET, &client_addr.sin_addr, buffers.ip_str, INET_ADDRSTRLEN);

                if (nfds < MAX_CLIENTS + 1) {
                    char wlcm_packet[WLCM_MSGLEN];
                    wlcm_packet[0] = MSG_HANDSHAKE;
                    strncpy(wlcm_packet + 1, "220\r\n", WLCM_MSGLEN - 1);
                    size_t welcome_msg = send(client, wlcm_packet, WLCM_MSGLEN, 0);
                    if (welcome_msg == (size_t)-1) {
                        printf("%s", strerror(errno));
                    }

                    printf("client %d connected\n", client);
                    #ifdef DEBUG
                    printf("Client %d connected from %s:%d\n", client, buffers.ip_str, ntohs(client_addr.sin_port));
                    #endif /* DEBUG */

                    /* Collect client info */
                    inet_ntop(AF_INET, &client_addr.sin_addr, cl[nfds].address.addr, INET_ADDRSTRLEN);
                    cl[nfds].address.port = ntohs(client_addr.sin_port);
                    init_client(&cl[nfds]);
                    
                    /* Add client to the fds array */
                    fds[nfds].fd = client;
                    fds[nfds].events = POLLIN;
                    fds[nfds].revents = 0;
                    nfds++;

                } 
                else {
                    printf("client: %s:%d refused\n", buffers.ip_str, ntohs(client_addr.sin_port));
                    char refuse_packet[RFS_MSGLEN];
                    refuse_packet[0] = MSG_HANDSHAKE;
                    strncpy(refuse_packet + 1, "403\r\n", RFS_MSGLEN - 1);
                    size_t refuse_msg = send(client, refuse_packet, RFS_MSGLEN, 0); 

                    if (refuse_msg == (size_t)-1) {
                        printf("%s\n", strerror(errno));
                    }

                    shutdown(client, SHUT_WR);
                    close(client);
                }
            }
        }

        for (int i = 1; i < nfds; i++) {
            if (fds[i].revents & POLLIN) {
                int res = recv(fds[i].fd, buffers.client_input, sizeof(buffers.client_input) - 1, 0);
                if (res <= 0) {
                    printf("client: %d disconnected\n", fds[i].fd);
                    drop_client(fds, cl, &nfds, i);
                    i--;
                }
                else {
                    switch(buffers.client_input[0]) {
                        case MSG_NAME: {
                            buffers.client_input[res] = '\0';
                            strncpy(cl[i].name, buffers.client_input + 1, NAME_LEN - 1);
                            cl[i].name[NAME_LEN - 1] = '\0';

                            #ifdef DEBUG
                            printf("name recieved: %s\n", buffers.client_input + 1);
                            #endif /* DEBUG */

                            break;
                        }
                        case MSG_CHAT: {
                            /* This may seem redundant but if a user joins via netcat or smth
                             * and doesnt abide by the handshake they can permanently take up a 
                             * spot in the fds struct and corrput the chat 
                             */
                            if (cl[i].name[0] == '\0') { 

                                #ifdef DEBUG
                                printf("client %d dropped\n", fds[i].fd);
                                #endif /* DEBUG */

                                char drop_packet[DROP_MSGLEN];
                                strcpy(drop_packet, "400");
                                size_t drop_msg = send(fds[i].fd, drop_packet, DROP_MSGLEN, 0);

                                if (drop_msg == (size_t)-1) {
                                    printf("%s\n", strerror(errno));
                                }

                                drop_client(fds, cl, &nfds, i);
                                i--;
                                break;
                            }

                            char* msg = buffers.client_input + 1;   
                            size_t len = res - 1;
                            /* Strip */
                            while (len > 0 && (msg[len-1] == '\n' || msg[len-1] == '\r' || msg[len-1] == ' ')) {
                                len--;
                            }
                            if (len == 0) {          
                                break;
                            }
                            msg[len] = '\0';
                            i8 store = store_message(&cl[i].messages, msg, len);
                            if (store == -1) {
                                send(fds[i].fd, "SERVER: msg too long gang\n", 26, 0);
                                break;
                            }

                            int n = snprintf(buffers.broadcast, sizeof(buffers.broadcast), "%s: %s", cl[i].name, msg);
                            size_t out_len = (n < 0) ? 0
                                : ((size_t)n < sizeof(buffers.broadcast)
                                    ? (size_t)n
                                    : sizeof(buffers.broadcast) - 1);

                            /* Broadcast to all other clients */
                            for (int j = 1; j < nfds; j++) {
                                if (j != i) {
                                    send(fds[j].fd, buffers.broadcast, out_len, 0);
                                }
                            }
                            
                            #ifdef DEBUG
                            printf("message from: %s\n%s\nlen: %d\n", cl[i].name, msg, res);
                            printf("==MSG ARENA FOR: %s===\n", cl[i].name);
                            print_arena_info(cl[i].messages.arena, 0);
                            #endif /* DEBUG */

                            break;            
                        }
                    }
                }
            }
        }
    }
}

void drop_client(struct pollfd* fds, client* cl, int* nfds, int i) {
    shutdown(fds[i].fd, SHUT_WR);
    close(fds[i].fd);
    arena_destroy(cl[i].messages.arena);

    fds[i] = fds[*nfds - 1];
    cl[i] = cl[*nfds - 1];
    (*nfds)--;
}

void init_client(client* cl) {
    cl->name[0] = '\0';
    cl->messages.arena = arena_create(MESSAGE_ARENA); 
    if (!cl->messages.arena) {
        printf("failed to malloc\n");
        exit(1);
    }
    cl->messages.head  = NULL;
    cl->messages.tail  = NULL;
    cl->messages.count = 0;
}

i8 store_message(messages* msg, const char* text, size_t len) {
    msg_node* node = arena_alloc(msg->arena, sizeof(msg_node) + len + 1);
    if (!node) {
        return -1;                   
    }

    node->next = NULL;
    node->len = len;
    memcpy(node->text, text, len);
    node->text[len] = '\0';

    if (msg->tail){ 
        msg->tail->next = node; 
    }
    else {
        msg->head = node;     
    }
    msg->tail = node;
    msg->count++;
    return 0;
}
