/* Host test of the cslink core: two links in one process joined by a lossy pipe. Exit code 0 = pass.
 *   gcc -std=c89 -Wall -Wextra -Werror -I.. cslink_test.c ../cslink.c */
#include <stdio.h>
#include <string.h>
#include "cslink.h"

typedef struct Pipe {
    unsigned char data[4096];
    unsigned int head, tail;
    unsigned long seed, sent;
    unsigned int drop, corrupt; /* one byte in N, 0 = never */
    int cut;
} Pipe;

static Pipe a_to_b, b_to_a;
static CsLink a, b;
static int failures;

#define CHECK(c) do { if (!(c)) { printf("line %d: %s\n", __LINE__, #c); ++failures; } } while (0)

static unsigned int noise(Pipe *p)
{
    p->seed = p->seed * 1103515245ul + 12345ul;
    return (unsigned int)((p->seed >> 16) & 0x7FFF);
}

static void write_pipe(void *context, const unsigned char *data, unsigned char length)
{
    Pipe *p = (Pipe *)context;
    unsigned char i, byte;
    for (i = 0; i < length; ++i) {
        ++p->sent;
        if (p->cut || (p->drop && noise(p) % p->drop == 0)) continue;
        byte = data[i];
        if (p->corrupt && noise(p) % p->corrupt == 0) byte ^= (unsigned char)(1 << (noise(p) & 7));
        p->data[p->head++ % sizeof(p->data)] = byte;
    }
}

static void deliver(Pipe *p, CsLink *to)
{
    while (p->tail != p->head) cslink_receive(to, p->data[p->tail++ % sizeof(p->data)]);
}

static void tick(void)
{
    deliver(&a_to_b, &b);
    deliver(&b_to_a, &a);
    cslink_frame(&a);
    cslink_frame(&b);
}

static void start(unsigned char wish_a, unsigned char wish_b, unsigned int nonce_a, unsigned int nonce_b,
                  unsigned int drop, unsigned int corrupt, unsigned long seed)
{
    memset(&a_to_b, 0, sizeof(a_to_b));
    memset(&b_to_a, 0, sizeof(b_to_a));
    a_to_b.drop = b_to_a.drop = drop;
    a_to_b.corrupt = b_to_a.corrupt = corrupt;
    a_to_b.seed = seed;
    b_to_a.seed = seed * 7 + 1;
    cslink_init(&a, write_pipe, &a_to_b, 1, 1, wish_a, nonce_a, 11);
    cslink_init(&b, write_pipe, &b_to_a, 1, 1, wish_b, nonce_b, 22);
}

static int connected(void)
{
    int i;
    for (i = 0; i < 4000; ++i) {
        tick();
        if (cslink_state(&a) == CSL_LINKED && cslink_state(&b) == CSL_LINKED) return 1;
    }
    return 0;
}

/* Runs `steps` lockstep steps; each side sends its own counter and checks the other's. */
static int run_steps(int steps)
{
    int done_a = 0, done_b = 0, i;
    unsigned int mine, theirs;
    for (i = 0; i < steps * 400 && (done_a < steps || done_b < steps); ++i) {
        if (done_a < steps) cslink_submit(&a, 1000u + (unsigned int)done_a, (unsigned int)done_a * 3u);
        if (done_b < steps) cslink_submit(&b, 5000u + (unsigned int)done_b, (unsigned int)done_b * 3u);
        if (cslink_result(&a, &mine, &theirs)) {
            CHECK(mine == 1000u + (unsigned int)done_a);
            CHECK(theirs == 5000u + (unsigned int)done_a);
            ++done_a;
        }
        if (cslink_result(&b, &mine, &theirs)) {
            CHECK(mine == 5000u + (unsigned int)done_b);
            CHECK(theirs == 1000u + (unsigned int)done_b);
            ++done_b;
        }
        tick();
    }
    return done_a == steps && done_b == steps;
}

int main(void)
{
    unsigned long seed;
    unsigned int value;
    int i;

    CHECK(cslink_crc((const unsigned char *)"123456789", 9) == 0x29B1u);

    /* Negotiation: roles and a shared seed; the guest takes the host's options. */
    start(CSLINK_HOST, CSLINK_JOIN, 5, 5000, 0, 0, 1);
    CHECK(connected());
    CHECK(a.role == CSLINK_HOST && b.role == CSLINK_JOIN);
    CHECK(a.seed == b.seed && a.seed != 0);
    CHECK(b.options == 11 && a.options == 11);
    CHECK(run_steps(600)); /* the step number wraps at 256 */

    start(CSLINK_AUTO, CSLINK_AUTO, 900, 400, 0, 0, 1);
    CHECK(connected());
    CHECK(a.role == CSLINK_JOIN && b.role == CSLINK_HOST && a.seed == b.seed);

    /* Both asked for the same role, and equal nonces. */
    start(CSLINK_HOST, CSLINK_HOST, 100, 200, 0, 0, 1);
    CHECK(connected() && a.role != b.role);
    start(CSLINK_AUTO, CSLINK_AUTO, 7, 7, 0, 0, 1);
    a.frames = 3; /* started at different times */
    CHECK(connected() && a.role != b.role && a.seed == b.seed);

    /* Damaged and lost bytes: every step still arrives, in order. */
    for (seed = 1; seed <= 40; ++seed) {
        start(CSLINK_HOST, CSLINK_JOIN, 1, 2, 60, 60, seed);
        CHECK(connected());
        CHECK(run_steps(300));
        CHECK(cslink_state(&a) == CSL_LINKED && cslink_state(&b) == CSL_LINKED);
    }

    /* A side that only waits for a slow player is not lost. */
    start(CSLINK_HOST, CSLINK_JOIN, 1, 2, 0, 0, 1);
    CHECK(connected());
    cslink_submit(&a, 1, 0);
    for (i = 0; i < 8000; ++i) tick();
    CHECK(cslink_state(&a) == CSL_LINKED && cslink_state(&b) == CSL_LINKED);
    cslink_submit(&b, 2, 0);
    for (i = 0; i < 5; ++i) tick();
    CHECK(cslink_result(&a, 0, &value) && value == 2);

    /* Cable pulled. */
    a_to_b.cut = b_to_a.cut = 1;
    cslink_submit(&a, 1, 0);
    for (i = 0; i < 2000; ++i) tick();
    CHECK(cslink_state(&a) == CSL_LOST);

    /* The games drift apart. */
    start(CSLINK_HOST, CSLINK_JOIN, 1, 2, 0, 0, 1);
    CHECK(connected());
    cslink_submit(&a, 1, 111);
    cslink_submit(&b, 1, 222);
    for (i = 0; i < 5; ++i) tick();
    CHECK(cslink_state(&a) == CSL_DESYNC && cslink_state(&b) == CSL_DESYNC);

    /* Another game, and leaving. */
    start(CSLINK_HOST, CSLINK_JOIN, 1, 2, 0, 0, 1);
    cslink_init(&b, write_pipe, &b_to_a, 2, 1, CSLINK_JOIN, 2, 0);
    for (i = 0; i < 200; ++i) tick();
    CHECK(cslink_state(&a) == CSL_BAD_VERSION && cslink_state(&b) == CSL_BAD_VERSION);
    start(CSLINK_HOST, CSLINK_JOIN, 1, 2, 0, 0, 1);
    CHECK(connected());
    cslink_close(&a);
    tick();
    CHECK(cslink_state(&b) == CSL_BYE);

    /* Restarted peer. */
    start(CSLINK_HOST, CSLINK_JOIN, 1, 2, 0, 0, 1);
    CHECK(connected());
    cslink_init(&b, write_pipe, &b_to_a, 1, 1, CSLINK_JOIN, 4242, 0);
    for (i = 0; i < 100; ++i) tick();
    CHECK(cslink_state(&a) == CSL_LOST);

    printf(failures ? "FAILED %d\n" : "PASS\n", failures);
    return failures != 0;
}
