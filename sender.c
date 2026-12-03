/*
 * sender.c
 * --------
 * Builds an example Entity State PDU, serializes it, and sends it as a
 * UDP packet to 127.0.0.1 (this same computer) on port 3000, where
 * receiver.c is listening.
 *
 * Run receiver.exe first, then this.
 *
 * Build (MinGW):  gcc sender.c -o sender.exe -lws2_32
 */
#include <stdio.h>
#include <winsock.h>     // Windows sockets API (Winsock)
#include "Pdu_Head.h"
int main(void)
{
    // Start Winsock (required before any socket call), version 2.2.
    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2),&wsa);

    // Create a UDP socket: AF_INET = IPv4, SOCK_DGRAM = datagrams (UDP).
    // A sender doesn't need bind(); the OS picks a free local port.
    SOCKET s = socket(AF_INET, SOCK_DGRAM,0);

    // Where to send: 127.0.0.1 is "localhost", i.e. this machine.
    // htons() puts the port in network (big-endian) byte order;
    // inet_addr() turns the dotted text address into the binary form.
    struct sockaddr_in dest = {0};
    dest.sin_family = AF_INET;
    dest.sin_port = htons(3000);
    dest.sin_addr.s_addr = inet_addr("127.0.0.1");

    //Example struct
    struct EntityState e ={0};
    e.header.ver = 1;
    e.header.type = 1;
    e.ID = 42;
    e.x = 1.0, e.y = 2.0, e.z = 3.0;
    e.vx = 0.0; e.vy = 0.0; e.vz = 0.0;

    // Turn the struct into 42 big-endian bytes.
    uint8_t buf[64];
    size_t length = serialize(&e,buf);
    // Send the bytes. Note: this first send is repeated just below, so the
    // packet goes out twice (see "Known issues" in README).
    sendto(s, (const char*)buf, length, 0,(struct sockaddr*)&dest, sizeof(dest));

    // Second send, this time checking the result. sendto() returns the
    // number of bytes sent, or SOCKET_ERROR on failure.
    int n = sendto(s, (const char*)buf, (int)length, 0, (struct sockaddr*)&dest, sizeof(dest));
    if (n == SOCKET_ERROR) printf("sendto failed: %d\n", WSAGetLastError());
    else printf("sent %d bytes\n", n);
    // Clean up: close the socket and shut Winsock down.
    closesocket(s);
    WSACleanup();
    return 0;
}
