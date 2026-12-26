/* cslink: two machines, one game, over a null-modem cable.
 *
 * C89, no heap, 16 bit arithmetic only (it runs on a 6502). The library knows nothing about hardware: it is fed the
 * received bytes and writes through a callback; cslink_port.h is the matching serial driver per machine.
 *
 * Model: LOCKSTEP. Both machines run the same deterministic game. Play advances in STEPS; in every step each side
 * submits one 16 bit value (its input, a key, or 0) plus an optional 16 bit hash of its game state, and no side goes
 * on until it has the other side's value. Differing hashes end the link (CSL_DESYNC) instead of letting the two
 * screens drift apart. Lost and damaged frames are repeated automatically.
 *
 * Frame on the wire: 0xA5, type, seq, len, payload[len], CRC-16/CCITT (type..payload), low byte first.
 * See docs/serial-link.md for the protocol.
 */
#ifndef CSLINK_H
#define CSLINK_H

#define CSLINK_PROTOCOL 1
#define CSLINK_SYNC 0xA5
#define CSLINK_PAYLOAD_MAX 9
#define CSLINK_FRAME_MAX (CSLINK_PAYLOAD_MAX + 6)

/* Frame types: the ASCII codes of H, S, R, A, B as numbers, because cc65 turns character constants into PETSCII
 * and two different machines must use the same bytes. */
#define CSLINK_HELLO 0x48
#define CSLINK_STEP 0x53
#define CSLINK_REPEAT 0x52 /* a step sent again because the peer asked; never answered */
#define CSLINK_ALIVE 0x41
#define CSLINK_BYE 0x42

/* Link states (cslink_state). */
#define CSL_CONNECTING 0
#define CSL_LINKED 1
#define CSL_LOST 2        /* nothing heard for too long, or the peer was restarted */
#define CSL_BAD_VERSION 3 /* another protocol, game or game version on the other side */
#define CSL_DESYNC 4      /* the two games no longer agree */
#define CSL_BYE 5         /* the peer left */

/* Role wishes and roles. */
#define CSLINK_AUTO 0
#define CSLINK_HOST 1 /* player 1 */
#define CSLINK_JOIN 2 /* player 2 */

typedef void (*cslink_write_fn)(void *context, const unsigned char *data, unsigned char length);

typedef struct CsLink {
    cslink_write_fn write;
    void *context;
    unsigned char state, wish, role, game, version, options;
    unsigned int nonce, peer_nonce, seed;
    /* Timing, in calls of cslink_frame(). retry: resend interval; timeout: silence that loses the link. */
    unsigned int retry, timeout, since_send, silence, frames;
    /* Lockstep. */
    unsigned char step, have_local, have_peer, ready;
    unsigned int local_value, local_hash, peer_value, peer_hash;
    unsigned int previous_value, previous_hash, result_local, result_peer;
    /* Receiver. */
    unsigned char rx[CSLINK_FRAME_MAX];
    unsigned char rx_count;
    unsigned int errors; /* damaged frames seen */
} CsLink;

/* Starts connecting. `game` and `version` must be equal on both sides. `nonce` should differ between the machines
 * (a free running counter, the time the player took to press a key); `options` is the host's game setting, adopted
 * by the guest. */
void cslink_init(CsLink *link, cslink_write_fn write, void *context, unsigned char game, unsigned char version,
                 unsigned char wish, unsigned int nonce, unsigned char options);

/* Give the library every byte received, then call cslink_frame() once per video frame. */
void cslink_receive(CsLink *link, unsigned char byte);
void cslink_frame(CsLink *link);

unsigned char cslink_state(const CsLink *link);

/* Lockstep. submit: offers this side's value for the current step; returns 1 when it was taken, 0 while the link is
 * not up or the last result has not been collected. result: 1 once per completed step, with both values. */
int cslink_submit(CsLink *link, unsigned int value, unsigned int hash);
int cslink_result(CsLink *link, unsigned int *local, unsigned int *peer);

/* Tells the peer that this side leaves. */
void cslink_close(CsLink *link);

/* CRC-16/CCITT (polynomial 0x1021, initial 0xFFFF). */
unsigned int cslink_crc(const unsigned char *data, unsigned char length);

/* A 16 bit hash step for state checks: hash = cslink_hash(hash, byte). */
unsigned int cslink_hash(unsigned int hash, unsigned char byte);

#endif
