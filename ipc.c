/**
* @file ipc.c
 * @brief Moduł wspólny: IPC, semafory, taśmy, logowanie, czas, błędy.
 */
#include "common.h"

#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

/** Cennik i parametry odpadów. */
const odpad_info_t ODPADY[LICZBA_TYPOW] = {
    /* nazwa  obj masa  cena[gr] niebezp. */
    { "A",    1,   5,   100,     0 },
    { "B",    2,   4,   200,     0 },
    { "C",    3,   3,   300,     0 },
    { "D",    4,   2,   200,     0 },
    { "E",    5,   1,   100,     0 },
    { "F1",   6,   1,  -150,     1 },
    { "F2",   1,   6,  -250,     1 },
};
