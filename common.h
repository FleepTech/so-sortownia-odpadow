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

/** Maks. liczba śmieciarek (niezależnie od limitu procesów). */
#define S_MAX           200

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

/** Bufor cykliczny taśmy (chroniony mutexem taśmy). */
typedef struct {
    odpad_t buf[TASMA_MAX_ELEM];
    int glowa;        /**< indeks do zdejmowania */
    int ogon;         /**< indeks do wkładania   */
    int ile;          /**< liczba elementów      */
    int objetosc;     /**< suma objętości        */
    int masa;         /**< suma mas              */
} tasma_t;

/** Pamięć dzielona symulacji. */
typedef struct {
    params_t par;

    long long start_ms;      /**< moment startu (CLOCK_MONOTONIC, ms) */

    tasma_t t1;              /**< taśma 1: śmieciarki -> P1..P3       */
    tasma_t t2;              /**< taśma 2: P1..P3 -> P4 (F1, F2)      */

    /* Stan hali i procesów (chroniony SEM_MUTEX_STAN). */
    pid_t przy_tasmie;       /**< PID rozładowującej (0 = brak)       */
    int   w_hali;            /**< śmieciarki w hali                   */
    int   rozladowuje;       /**< rozładowujące (powinno być <= 1)    */
    int   aktywne_smieciarki;/**< śmieciarki, które jeszcze pracują   */
    int   koniec_dnia;       /**< 1 = sygnał 3 lub koniec Tk          */
    int   p4_w_trasie;       /**< 1 = P4 wywozi odpady                */
    int   ciez_objetosc;     /**< bieżący ładunek ciężarówki          */
    int   ciez_masa;

    pid_t pid_dyspozytor;
    pid_t pid_kasa;
    pid_t pid_p4;
    pid_t pgid_smieciarek;   /**< grupa procesów śmieciarek (sygnał 3) */
} shm_t;

enum {
    SEM_HALA = 0,     /**< wolne miejsca w hali (3)                      */
    SEM_ROZLADUNEK,   /**< tylko jedna śmieciarka przy taśmie (1)        */
    SEM_T1_OBJ,       /**< wolna objętość taśmy 1 (K)                    */
    SEM_T1_MASA,      /**< wolny udźwig taśmy 1 (Mt)                     */
    SEM_T1_ELEM,      /**< liczba odpadów na taśmie 1 (0)                */
    SEM_T2_WOLNE,     /**< wolne miejsca na taśmie 2 (T2)                */
    SEM_T2_ELEM,      /**< liczba odpadów na taśmie 2 (0)                */
    SEM_MUTEX_T1,     /**< wyłączny dostęp do bufora taśmy 1 (1)         */
    SEM_MUTEX_T2,     /**< wyłączny dostęp do bufora taśmy 2 (1)         */
    SEM_MUTEX_STAN,   /**< wyłączny dostęp do pól stanu w shm_t (1)      */
    SEM_MUTEX_LOG,    /**< wyłączny dostęp do pliku raportu (1)          */
    LICZBA_SEM
};

#define MIEJSC_W_HALI 3

/** mtype do kasy; odpowiedzi kasy mają mtype = PID kierowcy. */
#define MTYPE_KASA  1L

/** Rodzaje komunikatów. */
typedef enum {
    MSG_POSORTOWANO = 1, /**< pracownik -> kasa: {kierowca, typ}               */
    MSG_ROZLICZ,         /**< śmieciarka -> kasa: prośba o rozliczenie         */
    MSG_WYPLATA,         /**< kasa -> śmieciarka: kwota rozliczenia (może < 0) */
    MSG_SPLATA,          /**< śmieciarka -> kasa: spłata długu (kwota)         */
    MSG_UMOWA_ROZW,      /**< kasa -> śmieciarka: rozwiązanie umowy            */
    MSG_UMOWA_OK,        /**< kasa -> śmieciarka: dług spłacony                */
    MSG_KONIEC_KASY      /**< dyspozytor -> kasa: zakończ pracę                */
} rodzaj_msg_t;

/** Komunikat kolejki (rozmiar dla msgsnd/msgrcv: MSG_ROZMIAR). */
typedef struct {
    long  mtype;
    int   rodzaj;
    pid_t kierowca;
    int   typ;           /**< typ odpadu (MSG_POSORTOWANO)        */
    long  kwota_gr;      /**< kwota w groszach                    */
    int   koncowe;       /**< 1 = rozliczenie końcowe dnia        */
} msg_t;

#define MSG_ROZMIAR (sizeof(msg_t) - sizeof(long))

/* ---- Zmienne globalne procesu (ustawiane w ipc.c) ---- */

extern int    g_shmid;
extern int    g_semid;
extern int    g_msgid;
extern shm_t *g_shm;

/* ---- Kolory terminala (element wyróżniający) ---- */

#define KOL_RESET   "\033[0m"
#define KOL_CZERW   "\033[31m"
#define KOL_ZIEL    "\033[32m"
#define KOL_ZOLTY   "\033[33m"
#define KOL_NIEB    "\033[34m"
#define KOL_FIOL    "\033[35m"
#define KOL_TURK    "\033[36m"
#define KOL_BIALY   "\033[37m"

/* ---- Obsługa błędów ---- */
void blad_krytyczny(const char *kontekst);   /* perror + sprzątanie + exit(1) */
void blad_ostrzezenie(const char *kontekst); /* perror, praca trwa dalej       */
void ustaw_sprzatanie(void (*fn)(void));     /* sprzątanie przy błędzie krytycznym */

/* ---- Tożsamość procesu (do logów) ---- */
void ustaw_role(const char *rola, const char *kolor);

/* --- IPC --- */
void ipc_utworz(const params_t *par);  /* dyspozytor: tworzy i inicjuje wszystko */
void ipc_dolacz(void);                 /* procesy potomne: dołączenie po ftok()  */
void ipc_odlacz(void);                 /* shmdt() + zamknięcie raportu           */
void ipc_usun(void);                   /* dyspozytor: IPC_RMID wszystkiego       */

/** semop(); przerywalna=1: zwraca -1 po EINTR, inaczej ponawia. */
int  sem_operacja(struct sembuf *ops, size_t n, int przerywalna);
void sem_p(int nr);                 /* P (opuszczenie o 1) */
void sem_v(int nr);                 /* V (podniesienie o 1) */
int  sem_wartosc(int nr);

/* --- taśmy (wołać pod odpowiednim mutexem) --- */
void    tasma_wloz(tasma_t *t, odpad_t o);
odpad_t tasma_zdejmij(tasma_t *t);
odpad_t tasma_podejrzyj(const tasma_t *t);

/* --- logowanie --- */
void loguj(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

/* --- czas symulacji --- */
long long teraz_ms(void);            /* CLOCK_MONOTONIC w ms                  */
int  czas_sym_min(void);             /* minuty od północy w czasie symulacji  */
int  spij_min(int minuty);           /* 0 = przespano, -1 = przerwane sygnałem */
void format_czas(int min, char *buf, size_t n); /* "HH:MM" */

/* --- różne --- */
int  losuj(int a, int b);            /* liczba z przedziału [a, b] */
void losuj_init(void);               /* srand zależny od PID i czasu */

#endif
