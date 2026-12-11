#ifndef _CMDSEG_H_
#define _CMDSEG_H_

/* Licensed under the MIT license. See LICENSE in the project root. */

/* cmdseg.c -- bounded views of loader-owned CMD EXTRA/AUX groups. */
#define CMD_EXTRA   3
#define CMD_AUX1    5
#define CMD_AUX2    6
#define CMD_AUX3    7
#define CMD_AUX4    8
#define CMD_RDONLY  0
#define CMD_RDWR    1

#define CMDSEG_EOF      (-1)
#define CMDSEG_CLOSED   (-2)
#define CMDSEG_ARG      (-3)
#define CMDSEG_RANGE    (-4)
#define CMDSEG_RDONLY   (-5)
#define CMDSEG_MISSING  (-6)
#define CMDSEG_LARGE    (-7)

/* Caller-owned handle. Fields are private; use the functions below. */
typedef struct cmdseg {
    unsigned int _segment, _mode;
    unsigned long _start, _size, _pos;
} cmdseg_t;

typedef cmdseg_t cmdseg;  /* Original public spelling. */

#ifndef __STDC__
int cmdseg_open();
int cmdseg_slice();
unsigned long cmdseg_size();
unsigned long cmdseg_tell();
int cmdseg_seek();
long cmdseg_read();
long cmdseg_write();
int cmdseg_getc();
void cmdseg_close();
#else
int cmdseg_open(cmdseg_t *h, unsigned int group, unsigned int mode);
int cmdseg_slice(cmdseg_t *h, const cmdseg_t *parent,
                 unsigned long offset, unsigned long length);
unsigned long cmdseg_size(const cmdseg_t *h);
unsigned long cmdseg_tell(const cmdseg_t *h);
int cmdseg_seek(cmdseg_t *h, unsigned long offset);
long cmdseg_read(cmdseg_t *h, void *buffer, unsigned int count);
long cmdseg_write(cmdseg_t *h, const void *buffer, unsigned int count);
int cmdseg_getc(cmdseg_t *h);
void cmdseg_close(cmdseg_t *h);
#endif

#endif
