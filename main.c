/*
 * main.c
 * ------
 * Offline test of serialize(), no networking involved.
 * Fills in an EntityState, serializes it, and prints each byte in hex so
 * you can check the layout by eye against the table in Pdu_Head.h.
 *
 * Expected output starts with:
 *   01 01 00 2A 01 02 3F F0 00 00 00 00 00 00 ...
 *   ver type length=42 ID=0x0102 x=1.0 as a big-endian double
 */
#include <stdio.h>
#include <string.h>
#include "Pdu_Head.h"

int main(void) {
    struct EntityState e = {0};   // {0} sets every field to zero
    e.header.ver = 1;
    e.header.type = 1;
    e.ID = 0x0102;   // two different bytes, so you can see the byte order
    e.x = 1.0;

    uint8_t buf[64];   // bigger than the 42 bytes we need
    size_t n = serialize(&e, buf);

    printf("wrote %zu bytes\n", n);
    for (size_t i = 0; i < n; i++)
        printf("%02X ", buf[i]);   // %02X = two-digit uppercase hex
    printf("\n");
    return 0;
}
