/*
 * BRIDGE EAST / BRIDGE WEST -- a single-track bridge on two virtual consoles.
 * Start EAST first. Space requests entry; a second Space clears the bridge.
 * Leave one train on the bridge while the other approaches to see it wait.
 * After both programs return to the prompt, BRIDGE CLOSE removes the queue.
 *
 * The semaphore is the only shared game state. Each train owns its console
 * and draws its own view. No train needs a handle to the other process.
 */
#include <stdio.h>
#include <string.h>
#include "util.h"
#include "queue.h"

/* Static blocks live in DS. A zero-byte MX message needs no payload. */
static queue_desc_t descriptor;
static queue_request_t request;
static int detail;

static int failed(fn)
int fn;
{
    printf("Queue call %d failed (BDOS error %d).\n", fn, detail);
    return 1;
}

static void space()
{
    /* Blocking raw input on the supported Concurrent systems. No echo,
     * polling loop, or screen escape sequences are needed. */
    while (bdos(6, 253) != ' ') ;
}

int main(argc, argv)
int argc;
char **argv;
{
    int east, close_bridge;

    if (argc != 2 || (istrcmp(argv[1], "EAST", 0) &&
        istrcmp(argv[1], "WEST", 0) && istrcmp(argv[1], "CLOSE", 0))) {
        puts("Usage: BRIDGE EAST | WEST | CLOSE");
        return 1;
    }
    if (!queue_supported()) {
        puts("Requires CCP/M-86 3.1 or Concurrent DOS 4.1.");
        return 1;
    }
    east = !istrcmp(argv[1], "EAST", 0);
    close_bridge = !istrcmp(argv[1], "CLOSE", 0);
    memcpy(request.name, "MXBRIDGE", 8);
    request.count = 1;

    /* Only the creator seeds the semaphore. Writing another token when
     * joining an existing bridge would let two trains enter at once. */
    if ((detail = queue(QOPEN, &request))) {
        if (detail != QNOTFOUND) return failed(QOPEN);
        if (!east) {
            puts("Bridge closed. Run BRIDGE EAST to open it.");
            return !close_bridge;
        }
        memcpy(descriptor.name, request.name, 8);
        descriptor.flags = QF_MX;
        descriptor.slots = 1;
        if ((detail = queue(QMAKE, &descriptor))) return failed(QMAKE);
        if ((detail = queue(QOPEN, &request))) return failed(QOPEN);
        if ((detail = queue(QWRITE, &request))) return failed(QWRITE);
    }

    /* CLOSE is a station shutdown command, issued after all trains exit.
     * Claim the token first so an occupied bridge cannot be dismantled. */
    if (close_bridge) {
        if ((detail = queue(QTRYREAD, &request))) {
            if (detail != QEMPTY) return failed(QTRYREAD);
            puts("Bridge occupied.");
            return 1;
        }
        if ((detail = queue(QDELETE, &request))) {
            failed(QDELETE);
            if ((detail = queue(QWRITE, &request))) return failed(QWRITE);
            return 1;
        }
        puts("Bridge closed.");
        return 0;
    }

    puts(east ? "EAST  [####]> ----|=========|----" :
                "WEST          ----|=========|---- <[####]");
    puts("Space to approach.");
    space();
    /* The conditional read IS the acquisition if it succeeds. On empty,
     * show red and sleep in QREAD. The holder's QWRITE wakes a waiter.
     * There is no separate check-then-enter race or shared busy flag. */
    if ((detail = queue(QTRYREAD, &request))) {
        if (detail != QEMPTY) return failed(QTRYREAD);
        puts("RED: waiting at the signal.");
        if ((detail = queue(QREAD, &request))) return failed(QREAD);
    }
    puts(east ? "GREEN ----|=[####]>=|----" : "GREEN ----|=<[####]=|----");
    puts("Space to leave the bridge.");
    space();
    if ((detail = queue(QWRITE, &request))) return failed(QWRITE);
    puts("Track clear.");
    return 0;
}
