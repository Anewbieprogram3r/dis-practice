/*
 * receiver.c
 * ----------
 * Waits for one UDP packet on port 3000, decodes it as an Entity State
 * PDU, prints the fields, and exits.
 *
 * Start this program BEFORE sender.c. UDP does not store packets for
 * later: if nothing is listening when the packet arrives, it is dropped.
 *
 * Build (MinGW):  gcc receiver.c -o receiver.exe -lws2_32
 */
#include <stdio.h>
#include <winsock.h>     // Windows sockets API (Winsock)
#include "Pdu_Head.h"

int main(void)
{
    // Every Winsock program must call WSAStartup before using sockets.
    // MAKEWORD(2,2) asks for Winsock version 2.2.
    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2),&wsa);

    // Create a UDP socket: AF_INET = IPv4, SOCK_DGRAM = datagrams (UDP).
    SOCKET s = socket(AF_INET, SOCK_DGRAM,0);

    // Describe the local address to listen on: any network interface,
    // port 3000. htons() converts the port to network (big-endian) order.
    struct sockaddr_in me = {0};
    me.sin_family = AF_INET;
    me.sin_port = htons(3000);
    me.sin_addr.s_addr = htonl(INADDR_ANY);   // htonl: an IPv4 address is 32 bits
    // bind() attaches the socket to that address so the OS delivers
    // packets sent to port 3000 to us.
    bind (s, (struct sockaddr*)&me,sizeof(me));

    printf("waiting on port 3000.... \n");
    uint8_t buf[64];
    // recvfrom() blocks (waits) until a packet arrives, then copies it
    // into buf and returns its size in bytes. The two NULLs mean "I don't
    // need to know who sent it".
    int n = recvfrom(s, (char *)buf, sizeof(buf), 0, NULL, NULL);
    printf("got %d bytes \n", n);

    // Turn the raw bytes back into a struct and print it.
    struct EntityState e = {0};
    deserialize(buf, &e);
    printf("Version: %d , type: %d, ID: %d\n", e.header.ver, e.header.type, e.ID);
    printf("x: %f , y: %f, z: %f\n", e.x, e.y, e.z);
    printf("vx: %f , vy: %f, vz: %f\n", e.vx, e.vy, e.vz);
    // Clean up: close the socket and shut Winsock down.
    closesocket(s);
    WSACleanup();
    return 0;
}
