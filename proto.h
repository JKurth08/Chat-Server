/* Custom protocols for the server and client */
#ifndef PROTO_H
#define PROTO_H

#define MSG_HANDSHAKE   0x01
#define MSG_NAME        0x02
#define MSG_CHAT        0x03
#define MSG_DISCONNECT  0x04

#define PORT            8080
#define NAME_LEN        256

#define WLCM_MSGLEN     6
#define RFS_MSGLEN      6
#define DROP_MSGLEN     6

#endif /* PROTO_H */
