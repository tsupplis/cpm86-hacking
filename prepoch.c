/*
 * Print the system clock as Unix seconds using epoch_now() from util.lib.
 */
#include <stdio.h>
#include "util.h"

int main()
{
    long t = epoch_now();

    printf("%ld\n", t);
    return 0;
}
