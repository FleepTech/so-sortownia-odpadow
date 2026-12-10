/**
 * @file common.h
 * @brief Wspólne definicje symulacji "Sortownia odpadów" (Temat 7).
 */
#ifndef COMMON_H
#define COMMON_H

#define _GNU_SOURCE
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/msg.h>
#include <signal.h>
#include <stddef.h>

/** Ścieżka dla ftok(). */
#define FTOK_SCIEZKA   "."
#define FTOK_ID_SHM    'S'
#define FTOK_ID_SEM    'E'
#define FTOK_ID_MSG    'Q'

/** Prawa dostępu: tylko właściciel. */
#define PRAWA_IPC      0600

#define PLIK_RAPORT        "raport.txt"
#define PLIK_PODSUMOWANIE  "podsumowanie.txt"

/** Typy odpadów; ODPAD_KONIEC kończy pracę pracowników. */
typedef enum {
    ODPAD_A = 0,
    ODPAD_B,
    ODPAD_C,
    ODPAD_D,
    ODPAD_E,
    ODPAD_F1,
    ODPAD_F2,
    LICZBA_TYPOW,
    ODPAD_KONIEC = 99
} typ_odpadu_t;

/** Właściwości typu odpadu (cena w groszach). */
typedef struct {
    const char *nazwa;
    int objetosc;
    int masa;
    int cena_gr;
    int niebezpieczny;
} odpad_info_t;

/** Tabela odpadów (w ipc.c). */
extern const odpad_info_t ODPADY[LICZBA_TYPOW];

/** Odpad na taśmie: typ i PID kierowcy. */
typedef struct {
    int   typ;
    pid_t kierowca;
} odpad_t;

/** Maks. pojemność bufora taśmy (sztuki). */
#define TASMA_MAX_ELEM  1024

/** Maks. liczba odpadów w ładunku śmieciarki. */
#define LADUNEK_MAX     256

/** Parametry symulacji (ustawia dyspozytor; czasy w min. symulacji). */
typedef struct {
    int S;            /**< liczba śmieciarek                         */
    int M;            /**< ładowność śmieciarki (masa)               */
    int P;            /**< pojemność śmieciarki (objętość)           */
    int K;            /**< maks. objętość na taśmie 1                */
    int Mt;           /**< maks. masa na taśmie 1                    */
    int W;            /**< ładowność ciężarówki P4 (masa)            */
    int V;            /**< objętość ciężarówki P4                    */
    int T2;           /**< pojemność taśmy 2 (sztuki)                */
    int Tp;           /**< początek pracy [h]                        */
    int Tk;           /**< koniec pracy [h]                          */
    int skala_ms;     /**< ile ms rzeczywistych trwa 1 min symulacji */
    int ti_min, ti_max;   /**< czas powrotu śmieciarki [min sym.]   */
    int tw_min, tw_max;   /**< czas wywozu przez P4 [min sym.]      */
    int t_sort;           /**< czas sortowania 1 odpadu [min sym.]  */
    int kasa_min, kasa_max; /**< początkowe pieniądze kierowcy [zł] */
} params_t;

#endif
