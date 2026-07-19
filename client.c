#include "client.h"

int main(int argc, char** argv) {

    if (argc < 2 || argc > 2) {
        printf("./client <NAME>\n");
        exit(1);
    } 

    client_store buffers;

    /* Endpoint for communication */
    int sock = socket(AF_INET, SOCK_STREAM, 0);

    struct sockaddr_in remote_addr;
    remote_addr.sin_family = AF_INET;   /* AF_INET is an IpV4 addr */
    remote_addr.sin_port = htons(PORT);
    int result = inet_pton(AF_INET, "127.0.0.1", &remote_addr.sin_addr);  
    if (result != 1) {
        printf("%d\n", result);
    }

    inet_ntop(AF_INET, &remote_addr.sin_addr, buffers.ip_str, INET_ADDRSTRLEN);

    /* Connect to the socket */
    int connection = connect(sock, (struct sockaddr*)&remote_addr, sizeof(remote_addr));
    if (connection == -1) {
        printf("%s\n", strerror(errno));
    }

    /* Test connection - essentially our own protocol */
    int rec = recv(sock, buffers.wlcm_mes, sizeof(buffers.wlcm_mes) - 1, 0);
    if (rec > 0) {
        buffers.wlcm_mes[rec] = '\0';
        buffers.wlcm_mes[strcspn(buffers.wlcm_mes, "\r\n")] = '\0';  
        if (buffers.wlcm_mes[0] == MSG_HANDSHAKE) {
            if (strncmp(buffers.wlcm_mes + 1, "403", 3) == 0) {
                printf("chat room full... try again later\n");  
                close(sock);
                return 1;
            }
            else if(strncmp(buffers.wlcm_mes + 1, "220", 3) == 0) {
                printf("%s\n", buffers.wlcm_mes + 1);
            }
            else {
                printf("corrupted message\n");
                close(sock);
                return 1;
            }
        }
        else {
            printf("this shouldn't happen\n");
            close(sock);
            return 1;
        }
    }
    else if (rec == 0) {
        printf("server closed connection unexpectedly or server down\n");
        close(sock);
        return 1;
    } else {
        printf("%s\n", strerror(errno));
        close(sock);
        return 1;
    }

    char name[NAME_LEN];
    name[0] = MSG_NAME;
    strncpy(name + 1, argv[1], NAME_LEN - 2);
    name[NAME_LEN - 1] = '\0';
    size_t client_info = send(sock, name, sizeof(name), 0);
    if (client_info < 0) {
        printf("%s\n", strerror(errno));
        shutdown(sock, SHUT_WR);
        close(sock);
        return 1;
    }
 
    struct pollfd fds[2];
    /* Pull from stdin */
    fds[0].fd = STDIN_FILENO;
    fds[0].events = POLLIN;
    /* pull from server */
    fds[1].fd = sock;
    fds[1].events = POLLIN;

    for (;;) {
        poll(fds, 2, -1);

        if (fds[0].revents & POLLIN) {
            if (fgets(buffers.stdin_input, sizeof(buffers.stdin_input), stdin) == NULL) { 
                break;
            }
            buffers.output_mes[0] = MSG_CHAT;
            strncpy(buffers.output_mes + 1, buffers.stdin_input, sizeof(buffers.stdin_input) - 1);
            buffers.output_mes[strlen(buffers.stdin_input) + 1] = '\0';
            send(sock, buffers.output_mes, strlen(buffers.output_mes), 0);
        }

        if (fds[1].revents & POLLIN) {
            int rec = recv(sock, buffers.server_rec_buf, sizeof(buffers.server_rec_buf) - 1, 0);
            if (rec <= 0){ 
                break;
            }
            buffers.server_rec_buf[rec] = '\0';
            printf("%s\n", buffers.server_rec_buf);
        }
    }
 
   /* Drain pending server input before closing socket.
    * This is important: if we were to close the socket
    * after sending the data to the server, there could 
    * be a chance that our recieve buffer is unread (data
    * coming from server). If the socket is closed with unread
    * pending data then the client sends an RST to the server
    * and the server immediately closes the connection, potentially
    * resulting in some of our data being unread on the server.
    */
    shutdown(sock, SHUT_WR);
    for (;;) {
        int rec = recv(sock, buffers.server_rec_buf, sizeof(buffers.server_rec_buf) - 1, 0);
        if (rec < 0) {
            printf("%s\n", strerror(errno));
            break;
        }
        if (!rec) {
            break;
        }
        buffers.server_rec_buf[rec] = '\0';
        printf("%s\n", buffers.server_rec_buf);
    }

    close(sock);
    return 0;
}
