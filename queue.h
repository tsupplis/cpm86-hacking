#ifndef CPM86_QUEUE_H
#define CPM86_QUEUE_H

/* Native Concurrent queue ABI: 16-bit words and near pointers in DS.
 * Zero-initialize both blocks. Names are exactly eight space-padded bytes. */
typedef struct queue_desc {
    unsigned link;
    unsigned char network, origin;
    unsigned flags;
    char name[8];
    unsigned length, slots;     /* bytes per message and queue capacity */
    unsigned readers, writers, count, head, buffer; /* kernel bookkeeping */
} queue_desc_t;

typedef struct queue_request {
    unsigned char flags, network;
    unsigned handle, count;     /* QOPEN sets handle; count is in messages */
    char *buffer;               /* near message buffer; unused for MX */
    char name[8];
} queue_request_t;

#define QMAKE      134
#define QOPEN      135
#define QDELETE    136
#define QREAD      137
#define QTRYREAD   138
#define QWRITE     139
#define QTRYWRITE  140

#define QNOTFOUND    9
#define QINUSE      10
#define QEMPTY      14
#define QFULL       15
#define QF_MX        1

/* queue() accepts a queue_desc_t for QMAKE, a queue_request_t otherwise.
 * It returns zero on success or the native BDOS error. qcall() preserves
 * the raw word result for callers that also need the register-level ABI. */
#ifdef __STDC__
int queue_supported(void);
int queue(int function, void *block);
unsigned qcall(int function, void *block, int *detail);
#else
int queue_supported();
int queue();
unsigned qcall();
#endif

#endif
