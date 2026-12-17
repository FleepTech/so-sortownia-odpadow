/**
 * @file dyspozytor.c
 * @brief Proces główny: parametry, uruchamianie procesów, sygnały, sprzątanie.
 */
#include "common.h"

#include <errno.h>
#include <limits.h>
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

static void pomoc(const char *prog)
{
    params_t d;
    parametry_domyslne(&d);
    printf("Użycie: %s [NAZWA=wartość ...]\n\nParametry (domyślnie):\n", prog);
    for (size_t i = 0; i < LICZBA_PARAMETROW; i++)
        printf("  %-9s %-38s (%d)\n", PARAMETRY[i].nazwa, PARAMETRY[i].opis,
               *pole(&d, &PARAMETRY[i]));
    printf("\nPrzykład: %s S=10 K=20 Mt=80 Tp=8 Tk=16\n", prog);
}

/** Zamienia tekst na int (strtol + errno); 0 = poprawna liczba. */
static int na_liczbe(const char *tekst, int *wynik)
{
    char *koniec;
    errno = 0;
    long v = strtol(tekst, &koniec, 10);
    if (errno == ERANGE || v < INT_MIN || v > INT_MAX)
        return -1;
    if (koniec == tekst || *koniec != '\0')
        return -1;
    *wynik = (int)v;
    return 0;
}

/** Wczytuje argumenty NAZWA=wartość; -1 przy błędnym argumencie. */
static int wczytaj_parametry(int argc, char **argv, params_t *p)
{
    int bledy = 0;
    for (int i = 1; i < argc; i++) {
        char *rowna = strchr(argv[i], '=');
        if (!rowna) {
            fprintf(stderr, "Niepoprawny argument \"%s\" (oczekiwano NAZWA=wartość)\n", argv[i]);
            bledy++;
            continue;
        }
        size_t dl = (size_t)(rowna - argv[i]);
        const param_opis_t *o = NULL;
        for (size_t j = 0; j < LICZBA_PARAMETROW; j++)
            if (strlen(PARAMETRY[j].nazwa) == dl && strncmp(PARAMETRY[j].nazwa, argv[i], dl) == 0)
                o = &PARAMETRY[j];
        if (!o) {
            fprintf(stderr, "Nieznany parametr \"%.*s\" (lista: -h)\n", (int)dl, argv[i]);
            bledy++;
            continue;
        }
        if (na_liczbe(rowna + 1, pole(p, o)) == -1) {
            fprintf(stderr, "Parametr %s: \"%s\" nie jest liczbą całkowitą\n", o->nazwa, rowna + 1);
            bledy++;
        }
    }
    return bledy ? -1 : 0;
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

    if (argc > 1 && (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0)) {
        pomoc(argv[0]);
        return EXIT_SUCCESS;
    }
    
    parametry_domyslne(&par);
    if (wczytaj_parametry(argc, argv, &par) == -1) {
        fprintf(stderr, "Pomoc: %s -h\n", argv[0]);
        return EXIT_FAILURE;
    }
    wypisz_parametry(&par);

    return EXIT_SUCCESS;
}
