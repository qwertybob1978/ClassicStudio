/* cslink protocol core. See cslink.h. */
#include <string.h>
#include "cslink.h"

#define LOW(v) ((unsigned char)((v) & 255))
#define HIGH(v) ((unsigned char)(((v) >> 8) & 255))
#define WORD(p) ((unsigned int)(p)[0] | ((unsigned int)(p)[1] << 8))

unsigned int cslink_crc(const unsigned char *data, unsigned char length)
{
    unsigned int crc = 0xFFFFu;
    unsigned char i, bit;
    for (i = 0; i < length; ++i) {
        crc ^= (unsigned int)data[i] << 8;
        for (bit = 0; bit < 8; ++bit)
            crc = (crc & 0x8000u) ? (unsigned int)((crc << 1) ^ 0x1021u) : (unsigned int)(crc << 1);
        crc &= 0xFFFFu;
    }
    return crc;
}

unsigned int cslink_hash(unsigned int hash, unsigned char byte)
{
    return ((hash << 5) + hash + byte) & 0xFFFFu;
}

static void send_frame(CsLink *link, unsigned char type, unsigned char seq, const unsigned char *payload, unsigned char length)
{
    unsigned char frame[CSLINK_FRAME_MAX];
    unsigned int crc;
    frame[0] = CSLINK_SYNC;
    frame[1] = type;
    frame[2] = seq;
    frame[3] = length;
    if (length) memcpy(frame + 4, payload, length);
    crc = cslink_crc(frame + 1, (unsigned char)(length + 3));
    frame[4 + length] = LOW(crc);
    frame[5 + length] = HIGH(crc);
    link->write(link->context, frame, (unsigned char)(length + 6));
}

static void send_hello(CsLink *link)
{
    unsigned char p[9];
    p[0] = CSLINK_PROTOCOL;
    p[1] = link->game;
    p[2] = link->version;
    p[3] = (unsigned char)(link->wish | (link->state == CSL_LINKED ? 0x80 : 0));
    p[4] = LOW(link->nonce);
    p[5] = HIGH(link->nonce);
    p[6] = LOW(link->peer_nonce);
    p[7] = HIGH(link->peer_nonce);
    p[8] = link->options;
    send_frame(link, CSLINK_HELLO, 0, p, 9);
    link->since_send = 0;
}

static void send_step(CsLink *link, unsigned char type, unsigned char step, unsigned int value, unsigned int hash)
{
    unsigned char p[4];
    p[0] = LOW(value);
    p[1] = HIGH(value);
    p[2] = LOW(hash);
    p[3] = HIGH(hash);
    send_frame(link, type, step, p, 4);
}

void cslink_init(CsLink *link, cslink_write_fn write, void *context, unsigned char game, unsigned char version,
                 unsigned char wish, unsigned int nonce, unsigned char options)
{
    memset(link, 0, sizeof(*link));
    link->write = write;
    link->context = context;
    link->game = game;
    link->version = version;
    link->wish = wish;
    link->options = options;
    link->nonce = (nonce & 0xFFFFu) ? (nonce & 0xFFFFu) : 1;
    link->retry = 40;
    link->timeout = 1800;
    link->since_send = 40; /* the first cslink_frame() says hello */
}

static void complete_step(CsLink *link)
{
    if (link->local_hash != link->peer_hash) {
        link->state = CSL_DESYNC;
        return;
    }
    link->result_local = link->local_value;
    link->result_peer = link->peer_value;
    link->previous_value = link->local_value;
    link->previous_hash = link->local_hash;
    link->have_local = link->have_peer = 0;
    link->ready = 1;
    ++link->step;
}

static void connect(CsLink *link, unsigned char peer_wish, unsigned char peer_options)
{
    unsigned char host;
    if (link->wish == CSLINK_HOST && peer_wish != CSLINK_HOST) host = 1;
    else if (link->wish == CSLINK_JOIN && peer_wish != CSLINK_JOIN) host = 0;
    else if (peer_wish == CSLINK_HOST && link->wish != CSLINK_HOST) host = 0;
    else if (peer_wish == CSLINK_JOIN && link->wish != CSLINK_JOIN) host = 1;
    else host = link->nonce < link->peer_nonce;
    link->role = host ? CSLINK_HOST : CSLINK_JOIN;
    if (!host) link->options = peer_options;
    link->seed = host ? (unsigned int)((link->nonce ^ (link->peer_nonce << 5) ^ (link->peer_nonce >> 3)) & 0xFFFFu)
                      : (unsigned int)((link->peer_nonce ^ (link->nonce << 5) ^ (link->nonce >> 3)) & 0xFFFFu);
    if (!link->seed) link->seed = 1;
    link->state = CSL_LINKED;
    link->silence = 0;
}

static void hello(CsLink *link, const unsigned char *p)
{
    unsigned int nonce = WORD(p + 4), echo = WORD(p + 6);
    unsigned char peer_linked = (unsigned char)(p[3] & 0x80);
    if (p[0] != CSLINK_PROTOCOL || p[1] != link->game || p[2] != link->version) {
        if (link->state == CSL_CONNECTING) {
            send_hello(link); /* so that the other side can report it too */
            link->state = CSL_BAD_VERSION;
        }
        return;
    }
    if (link->state == CSL_CONNECTING) {
        if (nonce == link->nonce) {
            /* Equal by chance: pick another one and try again. */
            link->nonce = (unsigned int)((link->nonce * 75u + link->frames + 74u) & 0xFFFFu);
            if (!link->nonce) link->nonce = 1;
            link->peer_nonce = 0;
            return;
        }
        link->peer_nonce = nonce;
        if (echo == link->nonce) {
            connect(link, (unsigned char)(p[3] & 3), p[8]);
            if (!peer_linked) send_hello(link);
        } else {
            send_hello(link);
        }
    } else if (link->state == CSL_LINKED) {
        if (nonce != link->peer_nonce) link->state = CSL_LOST; /* the peer was restarted */
        else if (!peer_linked) send_hello(link);
    }
}

static void frame_in(CsLink *link, unsigned char type, unsigned char seq, const unsigned char *p, unsigned char length)
{
    link->silence = 0;
    if (type == CSLINK_HELLO) {
        if (length == 9) hello(link, p);
        return;
    }
    if (type == CSLINK_BYE) {
        if (link->state == CSL_LINKED) link->state = CSL_BYE;
        return;
    }
    if (link->state != CSL_LINKED || (type != CSLINK_STEP && type != CSLINK_REPEAT) || length != 4) return;
    if (seq == link->step) {
        if (!link->have_peer) {
            link->peer_value = WORD(p);
            link->peer_hash = WORD(p + 2);
            link->have_peer = 1;
            if (link->have_local) complete_step(link);
            else send_frame(link, CSLINK_ALIVE, link->step, 0, 0);
        } else if (!link->have_local) {
            send_frame(link, CSLINK_ALIVE, link->step, 0, 0);
        }
    } else if (type == CSLINK_STEP && seq == (unsigned char)(link->step - 1)) {
        /* The peer still waits for our previous value: it was lost. */
        send_step(link, CSLINK_REPEAT, seq, link->previous_value, link->previous_hash);
    }
}

/* Accepts frames from the receive buffer; after a bad one it looks for the next sync byte inside it. */
static void parse(CsLink *link)
{
    unsigned char length, total, skip;
    unsigned int crc;
    for (;;) {
        skip = 0;
        while (skip < link->rx_count && link->rx[skip] != CSLINK_SYNC) ++skip;
        if (skip) {
            link->rx_count = (unsigned char)(link->rx_count - skip);
            memmove(link->rx, link->rx + skip, link->rx_count);
        }
        if (link->rx_count < 4) return;
        length = link->rx[3];
        if (length <= CSLINK_PAYLOAD_MAX) {
            total = (unsigned char)(length + 6);
            if (link->rx_count < total) return;
            crc = cslink_crc(link->rx + 1, (unsigned char)(length + 3));
            if (crc == WORD(link->rx + 4 + length)) {
                frame_in(link, link->rx[1], link->rx[2], link->rx + 4, length);
                link->rx_count = (unsigned char)(link->rx_count - total);
                memmove(link->rx, link->rx + total, link->rx_count);
                continue;
            }
        }
        ++link->errors;
        --link->rx_count;
        memmove(link->rx, link->rx + 1, link->rx_count);
    }
}

void cslink_receive(CsLink *link, unsigned char byte)
{
    if (link->rx_count >= CSLINK_FRAME_MAX) link->rx_count = 0;
    link->rx[link->rx_count++] = byte;
    parse(link);
}

void cslink_frame(CsLink *link)
{
    ++link->frames;
    ++link->since_send;
    if (link->state == CSL_CONNECTING) {
        if (link->since_send >= link->retry) send_hello(link);
        return;
    }
    if (link->state != CSL_LINKED || !link->have_local) {
        link->silence = 0; /* only a side that waits for the peer can lose it */
        return;
    }
    if (++link->silence >= link->timeout) {
        link->state = CSL_LOST;
        return;
    }
    if (link->since_send >= link->retry) {
        send_step(link, CSLINK_STEP, link->step, link->local_value, link->local_hash);
        link->since_send = 0;
    }
}

unsigned char cslink_state(const CsLink *link)
{
    return link->state;
}

int cslink_submit(CsLink *link, unsigned int value, unsigned int hash)
{
    if (link->state != CSL_LINKED || link->have_local || link->ready) return 0;
    link->local_value = value & 0xFFFFu;
    link->local_hash = hash & 0xFFFFu;
    link->have_local = 1;
    link->silence = 0;
    link->since_send = 0;
    send_step(link, CSLINK_STEP, link->step, link->local_value, link->local_hash);
    if (link->have_peer) complete_step(link);
    return 1;
}

int cslink_result(CsLink *link, unsigned int *local, unsigned int *peer)
{
    if (!link->ready) return 0;
    link->ready = 0;
    if (local) *local = link->result_local;
    if (peer) *peer = link->result_peer;
    return 1;
}

void cslink_close(CsLink *link)
{
    if (link->state == CSL_LINKED) send_frame(link, CSLINK_BYE, 0, 0, 0);
    link->state = CSL_BYE;
}
