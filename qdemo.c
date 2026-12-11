#include <stdio.h>
#include <string.h>
#include "queue.h"

/*
 * Exercise the native queue API with one process acting as both endpoints.
 * A one-slot queue makes empty and full deterministic: neither operation
 * needs another process to wake it. The data is compared after reading,
 * and a final open verifies that deletion removed the name.
 *
 * The eight bytes are a fixed-size record. "HELLO" happens to be text;
 * BDOS copies all eight bytes, including the zero padding.
 */
#define MSGLEN 8

/* Keep BDOS blocks and message bytes in the work segment. */
static queue_desc_t descriptor;
static queue_request_t params;
static char payload[MSGLEN];
static char message[MSGLEN] = "HELLO";
/* Empty and full are expected outcomes in this demo. Check the precise
 * error so that an unrelated failure cannot satisfy a test. */
static int expect(fn, block, expected)
int fn, expected;
void *block;
{
    int result = queue(fn, block);
    if (result == expected) return 1;
    printf("BDOS %d returned %d (expected %d).\n", fn, result, expected);
    return 0;
}

int main()
{
    int ok;

    if (!queue_supported()) {
        puts("QDEMO requires CCP/M-86 3.1 or Concurrent DOS 4.1.");
        return 1;
    }
    memcpy(descriptor.name, "QDEMO41 ", 8);
    memcpy(params.name, descriptor.name, 8);
    descriptor.length = MSGLEN;
    descriptor.slots = 1;
    params.count = 1;
    params.buffer = payload;
    /* Create before opening: a name collision belongs to another owner.
     * Only the process that successfully created this queue deletes it. */
    if (!expect(QMAKE, &descriptor, 0))
        return 1;
    if (!expect(QOPEN, &params, 0)) {
        puts("Cannot obtain a handle to delete QDEMO41.");
        return 1;
    }

    memcpy(payload, message, MSGLEN);
    /* A failed second write must leave the first message available.
     * Clearing the destination before reading rules out a stale-buffer pass. */
    ok = expect(QTRYREAD, &params, QEMPTY) &&
         expect(QTRYWRITE, &params, 0) &&
         expect(QTRYWRITE, &params, QFULL);
    if (ok) {
        memset(payload, 0, MSGLEN);
        ok = expect(QTRYREAD, &params, 0);
        if (ok && memcmp(payload, message, MSGLEN) != 0) {
            puts("Queue payload mismatch.");
            ok = 0;
        }
        if (ok)
            ok = expect(QTRYREAD, &params, QEMPTY);
    }
    if (!expect(QDELETE, &params, 0))
        return 1;
    if (!expect(QOPEN, &params, QNOTFOUND) || !ok)
        return 1;
    puts("QDEMO PASS: empty, full, payload, deleted");
    return 0;
}
