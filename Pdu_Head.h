/*
 * Pdu_Head.h
 * ----------
 * Defines a simplified DIS-style "Entity State" PDU (Protocol Data Unit)
 * and the two functions that turn it into bytes and back again:
 *
 *   serialize()   struct  -> byte buffer  (used by sender.c and main.c)
 *   deserialize() byte buffer -> struct   (used by receiver.c)
 *
 * Why not just send the struct directly?
 *   1. The compiler may add hidden "padding" bytes between fields, so the
 *      in-memory struct is usually bigger than 42 bytes and its layout can
 *      differ between compilers.
 *   2. Different CPUs store multi-byte numbers in different orders
 *      ("endianness"). DIS, like most network protocols, uses big-endian
 *      (most significant byte first), while x86 PCs are little-endian.
 * So we write every field out by hand, one byte at a time, in big-endian
 * order. Both sides then agree on exactly what each byte means.
 *
 * Note: the functions are defined (not just declared) in this header. That
 * is fine here because each program includes it from a single .c file.
 */
#ifndef PDU_H
#define PDU_H
#include <stdint.h>   /* fixed-size integer types: uint8_t, uint16_t, ... */
#include <string.h>   /* memcpy */
#include <stddef.h>   /* size_t */

/* Size in bytes of a serialized Entity State PDU (see layout below). */
#define ENTITY_STATE_LENGTH 42

/* Header that starts every PDU. */
struct PduHeader
{
    uint8_t ver;      /* protocol version */
    uint8_t type;     /* PDU type (1 = Entity State in this practice code) */
    uint16_t length;  /* total PDU length in bytes (not read by serialize;
                         it always writes ENTITY_STATE_LENGTH instead) */

};

/* One entity (e.g. an aircraft): who it is, where it is, how it moves. */
struct EntityState
{
    struct PduHeader header;
    uint16_t ID;          /* entity identifier */
    double x, y, z;       /* position, 8 bytes each */
    float vx, vy, vz;     /* velocity, 4 bytes each */
};

/*
 * serialize: write *e into buf in big-endian order.
 *
 * buf must have room for at least ENTITY_STATE_LENGTH (42) bytes.
 * Returns the number of bytes written (always 42).
 *
 * Byte layout:
 *   offset  size  field
 *   0       1     header.ver
 *   1       1     header.type
 *   2       2     length (always 42)
 *   4       2     ID
 *   6       8     x  (IEEE-754 double)
 *   14      8     y
 *   22      8     z
 *   30      4     vx (IEEE-754 float)
 *   34      4     vy
 *   38      4     vz
 *   42            end
 */
size_t serialize (const struct EntityState *e, uint8_t *buf)
{
    //struct has 1 + 1 + 2 + 2 +(8*3) + (4*3) = 42 bytes. uint8_t takes only 8 bits (1 byte)
    size_t pos = 0;   // index of the next free byte in buf
    //Ver and type
    buf[pos++] = e-> header.ver;
    buf [pos++] = e-> header.type;
    //Length
    // A 16-bit value is split into two bytes: high byte first (>>8),
    // then low byte. The (uint8_t) cast keeps only the lowest 8 bits.
    buf [pos++] = (uint8_t)(ENTITY_STATE_LENGTH>>8);
    buf [pos++] = (uint8_t)(ENTITY_STATE_LENGTH);
    //ID
    buf [pos++] = (uint8_t)(e->ID>>8);
    buf [pos++] = (uint8_t) (e->ID);
    //double pos
    // You can't shift a double directly, so memcpy copies its 8 raw bytes
    // into a 64-bit integer. Then we take bytes from the top down:
    // shift by 56, 48, ... 0 bits, writing one byte each time.
    uint64_t bits;
    memcpy(&bits,&e->x,sizeof(bits));
    for (int s =56; s>=0; s-=8)
    {buf[pos++] = (uint8_t)(bits>>s);}
    memcpy(&bits,&e->y,sizeof(bits));
    for (int s =56; s>=0; s-=8)
    {buf[pos++] = (uint8_t)(bits>>s);}
    memcpy(&bits,&e->z,sizeof(bits));
    for (int s =56; s>=0; s-=8)
    {buf[pos++] = (uint8_t)(bits>>s);}

    //float velocity
    // Same idea for floats, but they are 4 bytes, so we use a 32-bit
    // integer and shift by 24, 16, 8, 0.
    uint32_t bytes;
    memcpy(&bytes,&e->vx,sizeof(bytes));
    for (int s =24; s>=0; s-=8)
    {buf[pos++] = (uint8_t)(bytes>>s);}
    memcpy(&bytes,&e->vy,sizeof(bytes));
    for (int s =24; s>=0; s-=8)
    {buf[pos++] = (uint8_t)(bytes>>s);}
    memcpy(&bytes,&e->vz,sizeof(bytes));
    for (int s =24; s>=0; s-=8)
    {buf[pos++] = (uint8_t)(bytes>>s);}

    return pos;
}

/*
 * deserialize: the reverse of serialize. Reads 42 big-endian bytes from
 * buf and fills in *e. The length field is skipped, so e->header.length
 * is left unchanged (it stays 0 if e was zero-initialised).
 */
void deserialize (const uint8_t *buf, struct EntityState *e)
{
    size_t pos = 0;   // index of the next byte to read from buf
    //Ver and type
    e-> header.ver = buf[pos++];
    e-> header.type =buf [pos++];
    //Length is skiped
    pos+=2;

    //ID
    // Rebuild the 16-bit value: high byte shifted up 8 bits, OR low byte.
    e->ID=(buf[pos]<<8) | buf[pos + 1];
    pos+=2;
    //double pos
    // Rebuild the 64-bit pattern: each loop shifts what we have left by
    // one byte and ORs the next byte into the bottom. After 8 bytes, memcpy
    // copies the raw bits back into the double.
    // (No need to reset bits between fields: after 8 shifts of 8 bits the
    // old value has been pushed out completely.)
    uint64_t bits = 0;
    for (int i = 0; i<8; i++)
    {bits = (bits <<8) | buf[pos++];}
    memcpy(&e->x,&bits,sizeof(bits));

    for (int i = 0; i<8; i++)
    {bits = (bits <<8) | buf[pos++];}
    memcpy(&e->y,&bits,sizeof(bits));

    for (int i = 0; i<8; i++)
    {bits = (bits <<8) | buf[pos++];}
    memcpy(&e->z,&bits,sizeof(bits));

    //float velocity
    // Same again for the three 4-byte floats.
    uint32_t bytes = 0;
    for (int i = 0; i<4; i++)
    {bytes = (bytes <<8) | buf[pos++];}
    memcpy(&e->vx,&bytes,sizeof(bytes));

    for (int i = 0; i<4; i++)
    {bytes = (bytes <<8) | buf[pos++];}
    memcpy(&e->vy,&bytes,sizeof(bytes));

    for (int i = 0; i<4; i++)
    {bytes = (bytes <<8) | buf[pos++];}
    memcpy(&e->vz,&bytes,sizeof(bytes));

}

#endif
