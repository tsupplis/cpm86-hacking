#include "sub.h"

/*
 * FCB for $$$     .SUB
 * Byte  0   : drive (0 = default)
 * Bytes 1-8 : filename, space-padded
 * Bytes 9-11: extension
 * Byte  12  : extent, 14: s2 (bit 7 = not modified), 15: record count (rc)
 * Bytes 16-31: allocation map
 * Byte 32   : current record (cr), auto-advanced by BDOS 21
 *
 * $$$.SUB is a stack read by the CCP from the last record down, inside
 * extent 0 only, so it holds at most 128 records.
 */
static char _fcb[33] = {
    0,                                  /* drive: default */
    '$','$','$',' ',' ',' ',' ',' ',   /* name: "$$$     " */
    'S','U','B',                        /* ext:  "SUB" */
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,  /* bytes 12-30 */
    0                                   /* cr (byte 32) */
};

static char _buf[128]; /* sector work buffer */
static int  _created;  /* 1 = file made by sub_open, 0 = existing file    */
static int  _base;     /* record count before sub_open (rollback point)  */

/* clear everything after the name so open/make start from extent 0 */
static void fcb_reset(void)
{
    int i;
    for (i = 12; i < 33; i++)
        _fcb[i] = 0;
}

int sub_open(int flags)
{
    if (flags != SUB_CREATE && flags != SUB_APPEND)
        return -1;

    _created = 0;
    _base    = 0;
    fcb_reset();

    if (flags == SUB_APPEND) {
        /* BDOS 15: open; push on top of the records already there */
        if ((bdos(15, _fcb) & 0xFF) != 0xFF) {
            _base = _fcb[15] & 0xFF;
            _fcb[32] = (char)_base;
            return 0;
        }
        /* Open can fail for an existing file. BDOS 17 writes a directory
         * record to DMA; keep it in our work buffer. Only create on a miss. */
        fcb_reset();
        bdos(26, _buf);
        if ((bdos(17, _fcb) & 0xFF) != 0xFF)
            return -1;
    } else {
        /* SUB_CREATE explicitly replaces the previous stack. */
        bdos(19, _fcb);
    }
    fcb_reset();

    /* BDOS 22: make (create) */
    if ((bdos(22, _fcb) & 0xFF) == 0xFF)
        return -1;

    _created = 1;
    return 0;
}

int sub_records(void)
{
    char probe[33];
    int i;

    /* Use a separate FCB so an open submit stack is left intact. */
    for (i = 0; i < 12; i++)
        probe[i] = _fcb[i];
    for (; i < 33; i++)
        probe[i] = 0;
    if ((bdos(15, probe) & 0xFF) == 0xFF)
        return 0;
    return probe[15] & 0xFF;    /* record count of extent 0 */
}

int sub_append(char *cmd)
{
    int i;
    int len;
    char c;

    /* the CCP only reads extent 0: 128 records */
    if ((_fcb[32] & 0xFF) >= 128 || _fcb[12] != 0)
        return -1;

    /* zero the sector buffer */
    for (i = 0; i < 128; i++)
        _buf[i] = 0;

    /* measure and upcase-copy the command */
    len = 0;
    while (cmd[len] != '\0' && len < 125) {
        c = cmd[len];
        if (c >= 'a' && c <= 'z')
            c = c - 'a' + 'A';
        _buf[1 + len] = c;
        len++;
    }

    /* sector layout: [0]=length, [1..len]=cmd, [len+1]=0x00, [len+2]='$' */
    _buf[0]       = (char)len;
    _buf[1 + len] = 0x00;
    _buf[2 + len] = '$';

    /* BDOS 26: set DMA address to _buf */
    bdos(26, _buf);

    /* BDOS 21: sequential write */
    if ((bdos(21, _fcb) & 0xFF) != 0)
        return -1;

    return 0;
}

int sub_close(void)
{
    /* BDOS 16: close file */
    if ((bdos(16, _fcb) & 0xFF) == 0xFF)
        return -1;

    return 0;
}

int sub_abort(void)
{
    if (_created) {
        /* A failed close is harmless only when deletion then succeeds.
           Otherwise report failure: the CCP may still see queued commands. */
        bdos(16, _fcb);
        return (bdos(19, _fcb) & 0xFF) == 0xFF ? -1 : 0;
    }

    /* drop what was pushed: same as a CCP pop -- lower rc, clear the
       "not modified" flag so close rewrites the directory entry */
    _fcb[15] = (char)_base;
    _fcb[14] = 0;
    if ((bdos(16, _fcb) & 0xFF) == 0xFF)
        return -1;

    return 0;
}

/* Restore a previously committed stack after the other user failed.
   Use an independent FCB: sub_open has replaced the library's rollback state. */
int sub_restore(int records)
{
    char fcb[33];
    int i;
    if (records < 0 || records > 128) return -1;
    fcb[0] = 0;
    for (i = 1; i < 12; i++) fcb[i] = "$$$     SUB"[i - 1];
    for (; i < sizeof(fcb); i++) fcb[i] = 0;
    if (!records) return (bdos(19, fcb) & 0xff) == 0xff ? -1 : 0;
    if ((bdos(15, fcb) & 0xff) == 0xff) return -1;
    if ((fcb[15] & 0xff) < records) return -1;
    fcb[15] = (char)records;
    fcb[14] = 0;             /* force directory update, as in sub_abort */
    return (bdos(16, fcb) & 0xff) == 0xff ? -1 : 0;
}

int sub_delete(void)
{
    /* BDOS 19: delete -- ignore error if file does not exist */
    fcb_reset();
    bdos(19, _fcb);
    return 0;
}
