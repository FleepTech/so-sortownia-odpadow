/**
 * @file dyspozytor.c
 * @brief Proces główny: parametry, uruchamianie procesów, sygnały, sprzątanie.
 */
#include "common.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- Parametry ---- */

/** Opis parametru: nazwa w linii poleceń i adres pola w params_t. */
typedef struct {
    const char *nazwa;
    size_t      przesuniecie;
    const char *opis;
} param_opis_t;

#define POLE(x) offsetof(params_t, x)

static const param_opis_t PARAMETRY[] = {
    { "S",        POLE(S),        "liczba śmieciarek" },
    { "M",        POLE(M),        "ładowność śmieciarki (masa)" },
    { "P",        POLE(P),        "pojemność śmieciarki (objętość)" },
    { "K",        POLE(K),        "maks. objętość na taśmie 1" },
    { "Mt",       POLE(Mt),       "maks. masa na taśmie 1" },
    { "W",        POLE(W),        "ładowność ciężarówki P4 (masa)" },
    { "V",        POLE(V),        "objętość ciężarówki P4" },
    { "T2",       POLE(T2),       "pojemność taśmy 2 (sztuki)" },
    { "Tp",       POLE(Tp),       "początek pracy [h]" },
    { "Tk",       POLE(Tk),       "koniec pracy [h]" },
    { "skala",    POLE(skala_ms), "ms rzeczywiste na 1 min symulacji" },
    { "ti_min",   POLE(ti_min),   "min. czas powrotu śmieciarki [min]" },
    { "ti_max",   POLE(ti_max),   "maks. czas powrotu śmieciarki [min]" },
    { "tw_min",   POLE(tw_min),   "min. czas wywozu P4 [min]" },
    { "tw_max",   POLE(tw_max),   "maks. czas wywozu P4 [min]" },
    { "t_sort",   POLE(t_sort),   "czas sortowania 1 odpadu [min]" },
    { "kasa_min", POLE(kasa_min), "min. pieniądze kierowcy [zł]" },
    { "kasa_max", POLE(kasa_max), "maks. pieniądze kierowcy [zł]" },
};

#define LICZBA_PARAMETROW (sizeof PARAMETRY / sizeof PARAMETRY[0])

/** Wartości domyślne (8 h pracy, 1 min symulacji = 50 ms). */
static void parametry_domyslne(params_t *p)
{
    memset(p, 0, sizeof *p);
    p->S = 5;   p->M = 60;  p->P = 40;
    p->K = 30;  p->Mt = 100;
    p->W = 30;  p->V = 30;  p->T2 = 10;
    p->Tp = 6;  p->Tk = 14; p->skala_ms = 50;
    p->ti_min = 30;   p->ti_max = 90;
    p->tw_min = 20;   p->tw_max = 60;
    p->t_sort = 2;
    p->kasa_min = 0;  p->kasa_max = 50;
}

static int *pole(params_t *p, const param_opis_t *o)
{
    return (int *)((char *)p + o->przesuniecie);
}

static void wypisz_parametry(const params_t *p)
{
    printf("Parametry symulacji:\n");
    for (size_t i = 0; i < LICZBA_PARAMETROW; i++)
        printf("  %-9s = %d\n", PARAMETRY[i].nazwa, *pole((params_t *)p, &PARAMETRY[i]));
}

/* ---- main ---- */

int main(int argc, char **argv)
{
    params_t par;

    ustaw_role("DYSPOZYTOR", KOL_BIALY);

    (void)argc;
    (void)argv;
    parametry_domyslne(&par);
    wypisz_parametry(&par);

    return EXIT_SUCCESS;
}
