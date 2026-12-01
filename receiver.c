#include <stdio.h>
#include <winsock.h>
#include "Pdu_Head.h"

int main(void)
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2),&wsa);

    SOCKET s = socket(AF_INET, SOCK_DGRAM,0);

    struct sockaddr_in me = {0};
    me.sin_family = AF_INET;
    me.sin_port = htons(3000);
    me.sin_addr.s_addr = htons (INADDR_ANY);
    bind (s, (struct sockaddr*)&me,sizeof(me));

    printf("waiting on port 3000.... \n");
    uint8_t buf[64];
    int n = recvfrom(s, (char *)buf, sizeof(buf), 0, NULL, NULL);
    printf("got %d btyes \n", n);

    struct EntityState e = {0};
    deserialize(buf, &e);
    printf("Version: %d , type: %d, ID: %d\n", e.header.ver, e.header.type, e.ID);
    printf("x: %f , y: %f, z: %f\n", e.x, e.y, e.z);
    printf("vx: %f , vy: %f, vz: %f\n", e.vx, e.vy, e.vz);
    closesocket(s);
    WSACleanup();
    return 0;
}