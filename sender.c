#include <stdio.h>
#include <winsock.h>
#include "Pdu_Head.h"
int main(void)
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2),&wsa);

    SOCKET s = socket(AF_INET, SOCK_DGRAM,0);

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

    uint8_t buf[64];
    size_t length = serialize(&e,buf);
    sendto(s, (const char*)buf, length, 0,(struct sockaddr*)&dest, sizeof(dest));

    int n = sendto(s, (const char*)buf, (int)length, 0, (struct sockaddr*)&dest, sizeof(dest));
    if (n == SOCKET_ERROR) printf("sendto failed: %d\n", WSAGetLastError());
    else printf("sent %d bytes\n", n);
    closesocket(s);
    WSACleanup();
    return 0;
}