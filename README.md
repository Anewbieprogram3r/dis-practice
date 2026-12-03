# DIS practice: sending an Entity State PDU over UDP

A small learning project in C for Windows. It builds a simplified
[DIS](https://en.wikipedia.org/wiki/Distributed_Interactive_Simulation)-style
**Entity State PDU** (the kind of message a flight simulator uses to say
"this aircraft is here, moving this fast"), turns it into bytes, and sends it
from one program to another over UDP using Winsock.

This is practice code, not a full DIS implementation. The real IEEE 1278.1
Entity State PDU is much larger; this one keeps just enough fields to learn
the ideas.

## Files

| File | What it does |
|------|--------------|
| `Pdu_Head.h` | The PDU structs plus `serialize()` (struct to bytes) and `deserialize()` (bytes to struct). |
| `sender.c` | Fills in an example entity, serializes it, and sends it by UDP to `127.0.0.1:3000`. |
| `receiver.c` | Listens on UDP port 3000, receives one packet, deserializes it, and prints the fields. |
| `main.c` | Offline test: serializes an entity and prints the bytes in hex. No networking. |

## How the pieces fit

```
 sender.c                                         receiver.c
 ─────────                                        ──────────
 struct EntityState                               struct EntityState
        │                                                ▲
        │ serialize()                       deserialize()│
        ▼                                                │
 42-byte buffer ──── sendto() ── UDP :3000 ── recvfrom() ──► 42-byte buffer
```

Both programs include `Pdu_Head.h`, so they agree on the byte layout.

### Why serialize at all?

You might expect to just `sendto()` the struct itself. Two things make that
unreliable:

1. **Padding.** The compiler can insert hidden bytes between struct fields so
   they line up in memory. `sizeof(struct EntityState)` is larger than 42 and
   can differ between compilers.
2. **Endianness.** x86 PCs store multi-byte numbers least significant byte
   first (little-endian). Network protocols, DIS included, use most
   significant byte first (big-endian).

`serialize()` writes each field out byte by byte in big-endian order, so the
bytes on the wire are always the same no matter which machine produced them.
Doubles and floats are handled by copying their raw bits into a `uint64_t` /
`uint32_t` with `memcpy` and then shifting bytes out from the top.

## PDU layout

All multi-byte fields are big-endian. Total size: **42 bytes**.

| Offset | Size | Field | Type |
|-------:|-----:|-------|------|
| 0  | 1 | `header.ver` (version) | `uint8_t` |
| 1  | 1 | `header.type` (1 = Entity State) | `uint8_t` |
| 2  | 2 | length (always 42) | `uint16_t` |
| 4  | 2 | `ID` (entity id) | `uint16_t` |
| 6  | 8 | `x` | `double` |
| 14 | 8 | `y` | `double` |
| 22 | 8 | `z` | `double` |
| 30 | 4 | `vx` | `float` |
| 34 | 4 | `vy` | `float` |
| 38 | 4 | `vz` | `float` |

`serialize()` always writes 42 into the length field (it ignores
`header.length`), and `deserialize()` skips that field when reading.

## Building on Windows

Each program has its own `main()`, so compile them **separately**. The
socket programs must link the Winsock library, `ws2_32`.

**MinGW / gcc** (from a terminal in this folder):

```
gcc sender.c   -o sender.exe   -lws2_32
gcc receiver.c -o receiver.exe -lws2_32
gcc main.c     -o main.exe
```

**Visual Studio** (from a "Developer Command Prompt"):

```
cl sender.c   ws2_32.lib
cl receiver.c ws2_32.lib
cl main.c
```

If you see errors like `undefined reference to WSAStartup` or
`unresolved external symbol __imp_socket`, the `ws2_32` library wasn't linked.

`main.c` uses only standard C, so it also builds on Linux or macOS.

## Running

Open two terminal windows in this folder.

1. **Start the receiver first:**
   ```
   receiver.exe
   ```
   It prints `waiting on port 3000....` and waits.

2. **Then run the sender** in the other window:
   ```
   sender.exe
   ```
   It prints `sent 42 bytes`.

3. Back in the receiver window you should see:
   ```
   got 42 btyes
   Version: 1 , type: 1, ID: 42
   x: 1.000000 , y: 2.000000, z: 3.000000
   vx: 0.000000 , vy: 0.000000, vz: 0.000000
   ```

The order matters because UDP doesn't queue messages for programs that
aren't running yet. If the receiver isn't listening when the packet arrives,
the packet is simply lost. Windows Firewall may ask whether to allow
`receiver.exe` the first time; allowing it on private networks is enough for
this localhost test.

To check the byte layout without networking, run `main.exe`. Its output
should begin with:

```
wrote 42 bytes
01 01 00 2A 01 02 3F F0 00 00 00 00 00 00 ...
```

That's version 1, type 1, length 0x002A (42), ID 0x0102, then `x = 1.0`
as a big-endian double (`3F F0 00 00 00 00 00 00`).

## Known issues

These are left in the code on purpose for now and are good small fixes to try:

- **`htons(INADDR_ANY)` should be `htonl(INADDR_ANY)`** in `receiver.c`. An
  IPv4 address is 32 bits, so it needs the *long* conversion `htonl`.
  `htons` only converts 16 bits. It happens to work because `INADDR_ANY` is
  0, and 0 is the same in any byte order, but it would break for any other
  address.
- **The sender calls `sendto()` twice** in `sender.c`, so two identical
  packets go out. The receiver only reads the first one and exits, so you
  won't notice, but the first (unchecked) call should be removed and only the
  second one, which checks for `SOCKET_ERROR`, kept.
- **"btyes" typo.** It should be "bytes". It appears as a variable name in
  `Pdu_Head.h` and in the receiver's `got %d btyes` message. (Similarly,
  `ENTIY_STATE_LENGTH` is missing a T.)
