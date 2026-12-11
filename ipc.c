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

int    g_shmid = -1;
int    g_semid = -1;
int    g_msgid = -1;
shm_t *g_shm   = NULL;

static const char *g_rola      = "?";
static const char *g_kolor     = KOL_RESET;
static void      (*g_sprzatanie)(void) = NULL;

/* ---- Obsługa błędów ---- */

void ustaw_sprzatanie(void (*fn)(void)) { g_sprzatanie = fn; }

/** Błąd krytyczny: perror() z rolą i PID, sprzątanie, exit(1). */
void blad_krytyczny(const char *kontekst)
{
    int e = errno;
    char buf[256];
    snprintf(buf, sizeof buf, "[%s %d] BŁĄD: %s", g_rola, (int)getpid(), kontekst);
    errno = e;
    perror(buf);
    if (g_sprzatanie) {
        void (*fn)(void) = g_sprzatanie;
        g_sprzatanie = NULL;          /* bez rekurencji */
        fn();
    }
    exit(EXIT_FAILURE);
}

/** Błąd niekrytyczny: tylko komunikat. */
void blad_ostrzezenie(const char *kontekst)
{
    int e = errno;
    char buf[256];
    snprintf(buf, sizeof buf, "[%s %d] OSTRZEŻENIE: %s", g_rola, (int)getpid(), kontekst);
    errno = e;
    perror(buf);
}

void ustaw_role(const char *rola, const char *kolor)
{
    g_rola  = rola;
    g_kolor = kolor;
}

