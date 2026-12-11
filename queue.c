/* C interface to the Concurrent queue calls implemented by qcall.asm. */
#include "queue.h"

/* A host-sized pointer or unexpected padding changes the BDOS wire layout. */
typedef char queue_desc_size_check[sizeof(queue_desc_t) == 28 ? 1 : -1];
typedef char queue_request_size_check[sizeof(queue_request_t) == 16 ? 1 : -1];

int queue_supported()
{
    unsigned version = qcall(12, 0, 0);
    return version == 0x1431 || version == 0x1441;
}

int queue(function, block)
int function;
void *block;
{
    static int detail;          /* qcall stores CX through a near DS pointer. */
    if (qcall(function, block, &detail) == 0) return 0;
    return detail;
}
