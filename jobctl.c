/*
 * JOBCTL and JOBEXEC for CCP/M-86 3.1 and Concurrent DOS 4.1.
 * Build with JOBEXEC defined for the worker. Both use the queue API in util.lib.
 *
 * Start JOBEXEC on a spare virtual console, directly or with JOBCTL START.
 * From another console: JOBCTL SUBMIT B:VER. The command runs with the
 * worker's drive, user area and console. A successful submit means queued.
 * After the last submission, JOBCTL STOP queues an empty message: earlier
 * commands finish first. Stop submitting before requesting shutdown.
 * The queue lives in memory and has no recovery across a reboot.
 */
#include <stdio.h>
#include <string.h>
#include "util.h"
#include "queue.h"

#define QNAME "JOBEXEC "
/* One queue slot holds a complete NUL-terminated command. A zero first
 * byte is reserved for STOP. A running command has already been dequeued,
 * so it occupies the worker, but none of the four waiting slots. */
static char command[128];
static queue_request_t request;

/* These diagnostics belong to the job client; queue() returns the same
 * error codes to programs that want to handle them silently. */
static int job_queue(fn, block)
int fn;
void *block;
{
    int detail = queue(fn, block);
    if (!detail) return 1;
    switch (detail) {
    case QNOTFOUND:  puts("JOBEXEC is not running."); break;
    case QINUSE: puts("Job queue already in use."); break;
    case QFULL: puts("Job queue full; try again later."); break;
    default: printf("Queue call %d failed (BDOS error %d).\n", fn, detail);
    }
    return 0;
}

#ifdef JOBEXEC
/* Creation descriptor, in native BDOS field order. Only name, record size
 * and capacity are inputs for this ordinary system-allocated queue. */
static queue_desc_t descriptor;

static int run_worker()
{
    int ok, detail;

    /* QMAKE allocates buffer space before checking for duplicate names.
     * Check first so a second start also diagnoses a full queue pool. */
    detail = queue(QOPEN, &request);
    if (!detail) {
        puts("Job queue already in use.");
        return 1;
    }
    if (detail != QNOTFOUND) {
        printf("Queue lookup failed (BDOS error %d).\n", detail);
        return 1;
    }
    memcpy(descriptor.name, QNAME, 8);
    descriptor.length = sizeof(command);
    descriptor.slots = 4;
    /* QMAKE rejects a duplicate name atomically. Only its owner cleans up. */
    if (!job_queue(QMAKE, &descriptor)) return 1;
    if (!job_queue(QOPEN, &request)) return 1;
    /* Announce readiness after the handle is usable. QREAD is blocking;
     * there is no polling loop. The synchronous launch returns console
     * ownership to this worker before it reads the next ordinary job.
     * Children that detach themselves can continue independently. */
    puts("JOBEXEC ready.");
    for (;;) {
        ok = job_queue(QREAD, &request);    /* sleeps while empty */
        if (!ok || !command[0]) break;
        /* The queue is named and other programs can write to it. Bound the
         * string even if another sender supplied an unterminated record. */
        command[sizeof(command) - 1] = 0;
        printf("> %s\n", command);
        if (p_spawn(command)) puts("Could not launch command.");
    }
    if (!job_queue(QDELETE, &request)) return 1;
    return !ok;
}
#endif

int main(argc, argv)
int argc;
char **argv;
{
#ifndef JOBEXEC
    unsigned char *tail = (unsigned char *)0x80;
    unsigned i, n;
#endif
    if (!queue_supported()) {
        puts("Requires CCP/M-86 3.1 or Concurrent DOS 4.1.");
        return 1;
    }
    memcpy(request.name, QNAME, 8);
    request.buffer = command;
    request.count = 1;
#ifdef JOBEXEC
    return run_worker();
#else
    /* START occupies this virtual console for the worker's lifetime.
     * SUBMIT and STOP are short-lived clients on another console. */
    if (argc == 2 && !istrcmp(argv[1], "START", 0))
        return p_spawn("JOBEXEC") != 0;
    if (argc >= 3 && !istrcmp(argv[1], "SUBMIT", 0)) {
        /* DS:0080h holds a length byte followed by the command tail.
         * Skip the JOBCTL verb and its leading/trailing whitespace only.
         * Copy the rest verbatim, including quoting and embedded spaces.
         * Static initialization supplies the trailing NUL even at 127 bytes. */
        n = tail[0];
        if (n > 127) return 1;
        i = 1;
        while (i <= n && tail[i] <= ' ') ++i;
        while (i <= n && tail[i] > ' ') ++i;
        while (i <= n && tail[i] <= ' ') ++i;
        if (i > n) return 1;
        memcpy(command, tail + i, n - i + 1);
    } else if (argc != 2 || istrcmp(argv[1], "STOP", 0)) {
        puts("JOBCTL START | SUBMIT command [args] | STOP");
        return 1;
    }
    if (!job_queue(QOPEN, &request)) return 1;
    /* STOP follows the same FIFO path with an empty payload. QTRYWRITE
     * returns immediately, even when full. Success acknowledges acceptance
     * only; this client never waits for a child or collects its exit code. */
    return !job_queue(QTRYWRITE, &request);
#endif
}
