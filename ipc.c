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

int g_shmid = -1;
int g_semid = -1;
int g_msgid = -1;
shm_t *g_shm   = NULL;

static int g_fd_raport = -1;  /**< deskryptor pliku raportu */
static const char *g_rola      = "?";
static const char *g_kolor     = KOL_RESET;
static void      (*g_sprzatanie)(void) = NULL;

/** Unia dla semctl() (w Linuksie definiuje ją użytkownik). */
union semun {
    int                 val;    /**< wartość dla SETVAL */
    struct semid_ds *buf;    /**< bufor dla IPC_STAT, IPC_SET */
    unsigned short  *array;  /**< tablica dla GETALL, SETALL */
    struct seminfo  *__buf;  /**< bufor dla IPC_INFO (Linux) */
};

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


/* ---- Tworzenie / dołączanie / usuwanie IPC ---- */

/** Klucz ftok() dla danego id. */
static key_t klucz(int id)
{
    key_t k = ftok(FTOK_SCIEZKA, id);
    if (k == -1)
        blad_krytyczny("ftok");
    return k;
}

/** Otwiera raport z O_APPEND. */
static void otworz_raport(int obetnij)
{
    int flagi = O_WRONLY | O_CREAT | O_APPEND | (obetnij ? O_TRUNC : 0);
    g_fd_raport = open(PLIK_RAPORT, flagi, PRAWA_IPC);
    if (g_fd_raport == -1)
        blad_krytyczny("open " PLIK_RAPORT);
}

/** Tworzy i inicjuje IPC (IPC_EXCL wykrywa pozostałości). Tylko dyspozytor. */
void ipc_utworz(const params_t *par)
{
    /* Pamięć dzielona */
    g_shmid = shmget(klucz(FTOK_ID_SHM), sizeof(shm_t), IPC_CREAT | IPC_EXCL | PRAWA_IPC);
    if (g_shmid == -1) {
        if (errno == EEXIST)
            fprintf(stderr, "Struktury IPC już istnieją (poprzednia symulacja?). "
                            "Usuń je poleceniem: make clean-ipc\n");
        blad_krytyczny("shmget");
    }
    g_shm = shmat(g_shmid, NULL, 0);
    if (g_shm == (void *)-1) {
        g_shm = NULL;
        blad_krytyczny("shmat");
    }
    memset(g_shm, 0, sizeof(shm_t));
    g_shm->par      = *par;
    g_shm->start_ms = teraz_ms();
    g_shm->pid_dyspozytor = getpid();

    /* Semafory */
    g_semid = semget(klucz(FTOK_ID_SEM), LICZBA_SEM, IPC_CREAT | IPC_EXCL | PRAWA_IPC);
    if (g_semid == -1)
        blad_krytyczny("semget");

    unsigned short wartosci[LICZBA_SEM];
    wartosci[SEM_HALA] = MIEJSC_W_HALI;
    wartosci[SEM_ROZLADUNEK] = 1;
    wartosci[SEM_T1_OBJ] = (unsigned short)par->K;
    wartosci[SEM_T1_MASA] = (unsigned short)par->Mt;
    wartosci[SEM_T1_ELEM] = 0;
    wartosci[SEM_T2_WOLNE] = (unsigned short)par->T2;
    wartosci[SEM_T2_ELEM] = 0;
    wartosci[SEM_MUTEX_T1] = 1;
    wartosci[SEM_MUTEX_T2] = 1;
    wartosci[SEM_MUTEX_STAN] = 1;
    wartosci[SEM_MUTEX_LOG] = 1;

    union semun arg;
    arg.array = wartosci;
    if (semctl(g_semid, 0, SETALL, arg) == -1)
        blad_krytyczny("semctl SETALL");

    /* Kolejka komunikatów */
    g_msgid = msgget(klucz(FTOK_ID_MSG), IPC_CREAT | IPC_EXCL | PRAWA_IPC);
    if (g_msgid == -1)
        blad_krytyczny("msgget");

    otworz_raport(1);
}

/** Dołącza proces potomny do istniejących IPC. */
void ipc_dolacz(void)
{
    g_shmid = shmget(klucz(FTOK_ID_SHM), 0, 0);
    if (g_shmid == -1)
        blad_krytyczny("shmget (dołączenie)");
    g_shm = shmat(g_shmid, NULL, 0);
    if (g_shm == (void *)-1) {
        g_shm = NULL;
        blad_krytyczny("shmat (dołączenie)");
    }
    g_semid = semget(klucz(FTOK_ID_SEM), 0, 0);
    if (g_semid == -1)
        blad_krytyczny("semget (dołączenie)");
    g_msgid = msgget(klucz(FTOK_ID_MSG), 0);
    if (g_msgid == -1)
        blad_krytyczny("msgget (dołączenie)");

    otworz_raport(0);
}

/** Odłącza pamięć dzieloną i zamyka plik raportu. */
void ipc_odlacz(void)
{
    if (g_shm && shmdt(g_shm) == -1)
        blad_ostrzezenie("shmdt");
    g_shm = NULL;
    if (g_fd_raport != -1 && close(g_fd_raport) == -1)
        blad_ostrzezenie("close " PLIK_RAPORT);
    g_fd_raport = -1;
}

/** Usuwa wszystkie IPC (można wołać wielokrotnie). */
void ipc_usun(void)
{
    ipc_odlacz();
    if (g_shmid != -1 && shmctl(g_shmid, IPC_RMID, NULL) == -1)
        blad_ostrzezenie("shmctl IPC_RMID");
    if (g_semid != -1 && semctl(g_semid, 0, IPC_RMID) == -1)
        blad_ostrzezenie("semctl IPC_RMID");
    if (g_msgid != -1 && msgctl(g_msgid, IPC_RMID, NULL) == -1)
        blad_ostrzezenie("msgctl IPC_RMID");
    g_shmid = g_semid = g_msgid = -1;
}

int sem_operacja(struct sembuf *ops, size_t n, int przerywalna)
{
    for (;;) {
        if (semop(g_semid, ops, n) == 0)
            return 0;
        if (errno == EINTR) {
            if (przerywalna)
                return -1;
            continue;               /* przerwane sygnałem – ponów */
        }
        if (errno == EIDRM || errno == EINVAL)
            return -1;              /* zestaw usunięty */
        blad_krytyczny("semop");
    }
}

/** SEM_UNDO tylko dla semaforów zwalnianych przez ten sam proces (mutexy, hala, rozładunek). */
static short flaga_undo(int nr)
{
    switch (nr) {
        case SEM_HALA: case SEM_ROZLADUNEK:
        case SEM_MUTEX_T1: case SEM_MUTEX_T2:
        case SEM_MUTEX_STAN: case SEM_MUTEX_LOG:
            return SEM_UNDO;
        default:
            return 0;
    }
}

void sem_p(int nr)
{
    struct sembuf op = { (unsigned short)nr, -1, flaga_undo(nr) };
    sem_operacja(&op, 1, 0);
}

void sem_v(int nr)
{
    struct sembuf op = { (unsigned short)nr, +1, flaga_undo(nr) };
    sem_operacja(&op, 1, 0);
}

int sem_wartosc(int nr)
{
    int v = semctl(g_semid, nr, GETVAL);
    if (v == -1)
        blad_ostrzezenie("semctl GETVAL");
    return v;
}

void tasma_wloz(tasma_t *t, odpad_t o)
{
    t->buf[t->ogon] = o;
    t->ogon = (t->ogon + 1) % TASMA_MAX_ELEM;
    t->ile++;
    if (o.typ >= 0 && o.typ < LICZBA_TYPOW) {
        t->objetosc += ODPADY[o.typ].objetosc;
        t->masa     += ODPADY[o.typ].masa;
    }
}

odpad_t tasma_zdejmij(tasma_t *t)
{
    odpad_t o = t->buf[t->glowa];
    t->glowa = (t->glowa + 1) % TASMA_MAX_ELEM;
    t->ile--;
    if (o.typ >= 0 && o.typ < LICZBA_TYPOW) {
        t->objetosc -= ODPADY[o.typ].objetosc;
        t->masa     -= ODPADY[o.typ].masa;
    }
    return o;
}

odpad_t tasma_podejrzyj(const tasma_t *t)
{
    return t->buf[t->glowa];
}

/* ---- Czas symulacji ---- */

long long teraz_ms(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == -1)
        blad_krytyczny("clock_gettime");
    return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

/** Minuty od północy w czasie symulacji. */
int czas_sym_min(void)
{
    if (!g_shm)
        return 0;
    long long uplynelo = teraz_ms() - g_shm->start_ms;
    return g_shm->par.Tp * 60 + (int)(uplynelo / g_shm->par.skala_ms);
}

/** Sen na minuty symulacji (nanosleep); -1 gdy przerwał sygnał. */
int spij_min(int minuty)
{
    if (minuty <= 0 || !g_shm)
        return 0;
    long long ms = (long long)minuty * g_shm->par.skala_ms;
    struct timespec ts = { (time_t)(ms / 1000), (long)(ms % 1000) * 1000000L };
    if (nanosleep(&ts, NULL) == -1) {
        if (errno == EINTR)
            return -1;
        blad_ostrzezenie("nanosleep");
    }
    return 0;
}

void format_czas(int min, char *buf, size_t n)
{
    snprintf(buf, n, "%02d:%02d", (min / 60) % 100, min % 60);
}

/* ---- Logowanie ---- */

/** Loguje "[HH:MM] [ROLA pid] treść" do raportu (pod SEM_MUTEX_LOG) i na stdout. */
void loguj(const char *fmt, ...)
{
    char tresc[512], linia[640], hhmm[8];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(tresc, sizeof tresc, fmt, ap);
    va_end(ap);

    format_czas(czas_sym_min(), hhmm, sizeof hhmm);
    int n = snprintf(linia, sizeof linia, "[%s] [%-10s %6d] %s\n",
                     hhmm, g_rola, (int)getpid(), tresc);
    if (n < 0)
        return;
    if ((size_t)n >= sizeof linia)
        n = sizeof linia - 1;

    int mam_mutex = (g_semid != -1);
    if (mam_mutex)
        sem_p(SEM_MUTEX_LOG);

    if (g_fd_raport != -1) {
        ssize_t zapisano = 0;
        while (zapisano < n) {
            ssize_t w = write(g_fd_raport, linia + zapisano, (size_t)(n - zapisano));
            if (w == -1) {
                if (errno == EINTR)
                    continue;
                blad_ostrzezenie("write " PLIK_RAPORT);
                break;
            }
            zapisano += w;
        }
    }
    printf("%s%.*s%s\n", g_kolor, n - 1, linia, KOL_RESET);
    fflush(stdout);

    if (mam_mutex)
        sem_v(SEM_MUTEX_LOG);
}

/* ---- Losowanie ---- */

void losuj_init(void)
{
    srand((unsigned)(time(NULL) ^ (getpid() << 16)));
}

int losuj(int a, int b)
{
    if (b <= a)
        return a;
    return a + rand() % (b - a + 1);
}

