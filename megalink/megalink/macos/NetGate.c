// NetGate.c
// Ported from NetGate.cs

#include "NetGate.h"
#include "Edio.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#define CMD_TST 0xA0
#define CMD_TCP_OPEN 0xA1
#define CMD_TCP_CLOSE 0xA2
#define CMD_TCP_CLALL 0xA3
#define CMD_TCP_RD 0xA4
#define CMD_TCP_WR 0xA5
#define CMD_TCP_CANRD 0xA6
#define RSP_OK 0xB0
#define RSP_ERR 0xB1

static int tcp_clients[256] = {0};
static char tcp_hosts[256][256] = {{0}};

void NetGate_start(void* edio) {
    int link_act = 1;
    printf("Enter to NetGate mode\n");
    while (link_act) {
        unsigned char cmd = 0; // stub
        switch (cmd) {
            case CMD_TST:
                break;
            case CMD_TCP_OPEN:
                break;
            case CMD_TCP_CLOSE:
                break;
            case CMD_TCP_CLALL:
                break;
            case CMD_TCP_CANRD:
                break;
            case CMD_TCP_RD:
                break;
            case CMD_TCP_WR:
                break;
        }
    }
}
// TODO: Implement all command handlers and socket logic as needed
