# Temat 7 – Sortownia odpadów

**Autor:** Filip Hebda, nr albumu: 158063\
**Przedmiot:** Systemy operacyjne – projekt, studia niestacjonarne 2026/2027\
**Repozytorium GitHub:** https://github.com/FleepTech/so-sortownia-odpadow

---

## 1. Opis zadania

Sortownia odpadów pracuje w godzinach od **Tp** do **Tk**. Dla sortowni pracuje **S** śmieciarek o ładowności **M** (masa) i pojemności **P** (objętość), które zbierają odpady typów A, B, C, D, E, F1, F2.

Kierowcy prowadzą JDG i mają określoną (losową) ilość pieniędzy. Z sortownią rozliczają się 2 razy dziennie: w środku i na końcu dnia (zawsze wtedy, gdy śmieciarka wjedzie na teren sortowni, a kierowca pójdzie do kasy). Kasa wypłaca kierowcy kwotę wg cennika. Kwota może być ujemna i oznacza wtedy dług kierowcy wobec sortowni. Dług musi zostać spłacony natychmiast z posiadanych pieniędzy. Jeżeli kierowca nie spłaci długu, sortownia rozwiązuje z nim umowę i śmieciarka kończy pracę.

Śmieciarki pojawiają się przed bramą wjazdową w losowych momentach czasu, zapełnione losową liczbą odpadów. Na teren hali wyładowczej może jednocześnie wjechać maksymalnie **3 śmieciarki**: rozładunek wykonuje pierwsza, pozostałe czekają w kolejce. Po rozładunku śmieciarka wyjeżdża po kolejny ładunek i wraca po losowym czasie **Ti** (innym dla każdej śmieciarki).

### Typy odpadów

| Typ | Objętość | Masa | Cena     | Uwagi              |
|-----|----------|------|----------|--------------------|
| A   | 1        | 5    | 1,00 zł  |                    |
| B   | 2        | 4    | 2,00 zł  |                    |
| C   | 3        | 3    | 3,00 zł  |                    |
| D   | 4        | 2    | 2,00 zł  |                    |
| E   | 5        | 1    | 1,00 zł  |                    |
| F1  | 6        | 1    | -1,50 zł | odpad niebezpieczny |
| F2  | 1        | 6    | -2,50 zł | odpad niebezpieczny |

### Taśmy i pracownicy

- Śmieciarki zrzucają odpady bezpośrednio na **taśmę 1**. Taśma może jednocześnie przewozić maksymalnie **K** jednostek objętości i maksymalnie **Mt** jednostek masy (przy czym `K * 6 > Mt`, więc nie da się położyć samych najcięższych odpadów).
- Na końcu taśmy pracownicy **P1, P2, P3** sortują odpady wg typu i przekazują do kasy informację, który kierowca dostarczył dany surowiec.
- Odpady niebezpieczne (F1, F2) pracownicy P1–P3 odkładają na **taśmę 2**. Na jej końcu stoi ciężarówka o ładowności **W** i objętości **V**, którą zawsze trzeba załadować do pełna.
- Pracownik **P4** po załadowaniu wywozi odpady niebezpieczne i wraca po losowym czasie **Tw**. W tym czasie nie można zdejmować odpadów z taśmy 2.

### Polecenia dyspozytora (sygnały)

| Polecenie | Sygnał    | Adresat                                    | Działanie |
|-----------|-----------|--------------------------------------------|-----------|
| sygnał 1  | `SIGUSR1` | śmieciarka stojąca przy taśmie             | odjeżdża z hali, nie kończąc rozładunku |
| sygnał 2  | `SIGUSR2` | pracownik P4                               | odjeżdża ciężarówką z odpadami niebezpiecznymi, nawet niepełną |
| sygnał 3  | `SIGTERM` | wszystkie śmieciarki (grupa procesów)      | kierowcy kończą pracę; pracownicy kończą po posortowaniu wszystkich odpadów z taśm |

Raport z przebiegu symulacji (logi) jest zapisywany w pliku tekstowym.

---

## 2. Założenia projektowe i doprecyzowania

Zgodnie z pkt 1.3 regulaminu przyjmuję następujące doprecyzowania niejasności:

1. **Czas symulacji:** 1 minuta czasu symulacji = `TIME_SCALE` ms czasu rzeczywistego (domyślnie 100 ms). Dzień pracy (Tp–Tk) podawany jest w godzinach.
2. **Środek dnia:** rozliczenie śródzienne następuje przy pierwszym wjeździe śmieciarki po godzinie `(Tp + Tk) / 2`. Rozliczenie końcowe następuje przy ostatnim wjeździe przed Tk albo po otrzymaniu sygnału 3.
3. **Ładunek śmieciarki:** losowa lista odpadów, której łączna objętość ≤ P i łączna masa ≤ M.
4. **Rozładunek:** śmieciarka kładzie odpady na taśmę 1 pojedynczo. Jeżeli kolejny odpad nie mieści się w limicie objętości lub masy taśmy, śmieciarka czeka (blokująco, bez busy waiting) na zwolnienie miejsca.
5. **„Pełna” ciężarówka P4:** ciężarówka jest pełna, gdy kolejny odpad z taśmy 2 nie zmieściłby się w limicie W lub V. Wtedy P4 odjeżdża.
6. **Sygnał 1 bez śmieciarki przy taśmie:** jest ignorowany i odnotowywany w logu.
7. **Brama poza godzinami pracy:** śmieciarka przybywająca po Tk nie jest wpuszczana i kończy pracę (z rozliczeniem końcowym, jeśli jeszcze go nie było).
8. **Warunki poprawności parametrów:** `K ≥ 6`, `Mt ≥ 6`, `K * 6 > Mt`, `V ≥ 6`, `W ≥ 6`, `P ≥ 6`, `M ≥ 6`, `0 ≤ Tp < Tk ≤ 24`, `1 ≤ S ≤ S_MAX` (gdzie S_MAX wynika z limitu procesów użytkownika, sprawdzanego przez `getrlimit(RLIMIT_NPROC)`).

---

## 3. Architektura rozwiązania

### Procesy (każdy uruchamiany przez `fork()` + `exec()`)

| Program        | Liczba procesów | Rola |
|----------------|-----------------|------|
| `dyspozytor`   | 1               | proces główny: wczytuje i waliduje parametry, tworzy struktury IPC, uruchamia pozostałe procesy, wysyła sygnały 1–3 (menu interaktywne), na końcu sprząta zasoby |
| `smieciarka`   | S               | cykl: przyjazd → brama → hala → rozładunek → (kasa) → wyjazd → czas Ti |
| `pracownik`    | 3 (P1–P3)       | zdejmuje odpady z taśmy 1, sortuje, wysyła informację do kasy, odpady F1/F2 kładzie na taśmę 2 |
| `pracownik_p4` | 1               | ładuje ciężarówkę z taśmy 2, wywozi odpady niebezpieczne, wraca po czasie Tw |
| `kasa`         | 1               | sumuje należności kierowców, rozlicza kierowców, przyjmuje spłatę długu, rozwiązuje umowy |

### Mechanizmy IPC

- **Pamięć dzielona** (`shmget`, `shmat`): bufory cykliczne taśmy 1 i taśmy 2 (element = typ odpadu + PID kierowcy), aktualna objętość i masa na taśmach, PID śmieciarki przy taśmie, flagi stanu (koniec pracy, P4 w trasie).
- **Semafory System V** (`semget`, `semop`, `semctl`):
  - `HALA` (wartość początkowa 3) – limit śmieciarek w hali,
  - `ROZLADUNEK` (1) – tylko jedna śmieciarka rozładowuje,
  - `T1_OBJ` (K) i `T1_MASA` (Mt) – wolne jednostki objętości i masy na taśmie 1. Położenie odpadu to **jedna atomowa operacja `semop` na dwóch semaforach** (`-objętość`, `-masa`), co eliminuje zakleszczenie i busy waiting,
  - `T1_ELEM` – liczba odpadów na taśmie 1 (dla pracowników),
  - `T2_*` – analogiczne semafory dla taśmy 2,
  - `MUTEX_T1`, `MUTEX_T2`, `MUTEX_LOG` – wzajemne wykluczanie.
- **Kolejka komunikatów** (`msgget`, `msgsnd`, `msgrcv`):
  - pracownicy → kasa: `{PID kierowcy, typ odpadu}`,
  - śmieciarka ↔ kasa: żądanie rozliczenia, odpowiedź z kwotą, spłata długu albo informacja o rozwiązaniu umowy (`mtype` = PID kierowcy).
- **Sygnały** (`sigaction`, `kill`): SIGUSR1, SIGUSR2, SIGTERM oraz SIGINT (awaryjne zakończenie z posprzątaniem zasobów przez dyspozytora).
- **Pliki** (`open`, `write`, `close`): plik `raport.txt`, do którego wszystkie procesy dopisują logi (`O_APPEND`, zapis chroniony `MUTEX_LOG`), oraz `podsumowanie.txt` z rozliczeniem kasy na koniec dnia.

### Wymagania ogólne

- obsługa błędów wszystkich funkcji systemowych przez `perror()` i `errno` (własna funkcja zgłaszania błędów),
- minimalne prawa dostępu do struktur IPC (`0600`),
- usunięcie wszystkich struktur IPC po zakończeniu symulacji (`IPC_RMID`) i sprawdzenie, że nie zostały procesy zombie (`wait()`),
- podział na moduły: `common.h`/`ipc.c` (wspólne IPC i logowanie), osobne pliki źródłowe dla każdego programu,
- kompilacja i uruchomienie na serwerze `torus.uck.pk.edu.pl` (Makefile).

---

## 4. Testy

### Test 1 – Limity objętości i masy taśmy 1

**Cel:** sprawdzenie, że na taśmie 1 nigdy nie zostaje przekroczony limit K ani Mt.
**Parametry:** `K = 10`, `Mt = 20`, S = 5, ładunki śmieciarek z dużą liczbą ciężkich odpadów (A, F2).
**Przebieg:** śmieciarki rozładowują się, pracownicy celowo spowolnieni (dłuższy czas sortowania).
**Oczekiwany wynik:** w każdym wpisie logu „położono odpad” zachodzi `objętość ≤ 10` i `masa ≤ 20`. Śmieciarka czeka (stan „oczekuje na miejsce na taśmie”), zamiast przekroczyć limit. Brak zakleszczenia: symulacja kończy się normalnie.
**Weryfikacja:** skrypt `grep`/`awk` na `raport.txt` sprawdzający niezmiennik.

### Test 2 – Maksymalnie 3 śmieciarki w hali, rozładowuje tylko jedna

**Cel:** sprawdzenie semaforów `HALA` i `ROZLADUNEK`.
**Parametry:** S = 15, bardzo krótkie Ti (śmieciarki wracają niemal natychmiast).
**Oczekiwany wynik:** w każdym momencie w hali są maksymalnie 3 śmieciarki, a rozładunek wykonuje dokładnie jedna. Pozostałe czekają przed bramą. Każda śmieciarka w końcu wjeżdża (brak zagłodzenia).
**Weryfikacja:** licznik w logu przy wjeździe i wyjeździe z hali nigdy nie przekracza 3, a licznik rozładowujących nigdy nie przekracza 1.

### Test 3 – Ciężarówka z odpadami niebezpiecznymi (P4) i sygnał 2

**Cel:** sprawdzenie ładowania ciężarówki do pełna, blokady taśmy 2 podczas nieobecności P4 i działania sygnału 2.
**Parametry:** `W = 12`, `V = 12`, duży udział odpadów F1/F2, długi czas Tw.
**Przebieg:**
a) bez sygnałów: P4 odjeżdża dopiero, gdy kolejny odpad by się nie zmieścił,
b) wysłanie `SIGUSR2` do P4 przy częściowo załadowanej ciężarówce.
**Oczekiwany wynik:** a) ciężarówka nigdy nie przekracza W i V, a podczas nieobecności P4 nikt nie zdejmuje odpadów z taśmy 2 (pracownicy P1–P3 czekają, gdy taśma 2 jest pełna); b) P4 odjeżdża natychmiast z niepełnym ładunkiem, co jest odnotowane w logu.

### Test 4 – Sygnał 1: śmieciarka odjeżdża bez kończenia rozładunku

**Cel:** sprawdzenie, że przerwanie rozładunku nie powoduje zakleszczenia ani wycieku zasobów.
**Przebieg:** wysłanie `SIGUSR1` do śmieciarki w trakcie rozładunku, także wtedy, gdy czeka zablokowana na miejsce na taśmie (przerwanie `semop` → `EINTR`).
**Oczekiwany wynik:** śmieciarka zwalnia semafory `ROZLADUNEK` i `HALA`, opuszcza halę z pozostałą częścią ładunku, a kolejna śmieciarka zaczyna rozładunek. Odpady już położone na taśmie zostają posortowane i przypisane do właściwego kierowcy. Sygnał wysłany, gdy nikt nie stoi przy taśmie, jest ignorowany.

### Test 5 – Sygnał 3: zakończenie pracy i sprzątanie zasobów

**Cel:** sprawdzenie poprawnego zakończenia symulacji.
**Przebieg:** wysłanie `SIGTERM` (sygnał 3) w trakcie intensywnej pracy, gdy na obu taśmach są odpady.
**Oczekiwany wynik:** śmieciarki przestają przyjeżdżać i kończą pracę (z rozliczeniem końcowym). Pracownicy P1–P3 i P4 kończą dopiero po posortowaniu wszystkich odpadów z taśm. Dyspozytor czeka na wszystkie procesy potomne. Po zakończeniu `ipcs` nie pokazuje żadnych struktur użytkownika, a `ps` nie pokazuje procesów zombie.

### Test 6 – Dług kierowcy i rozwiązanie umowy

**Cel:** sprawdzenie komunikacji kasa ↔ kierowca i obsługi ujemnego rozliczenia.
**Parametry:** jedna śmieciarka z kwotą początkową 0 zł i ładunkami złożonymi wyłącznie z odpadów F1/F2, druga z kwotą wystarczającą na spłatę.
**Oczekiwany wynik:** pierwszy kierowca otrzymuje ujemne rozliczenie, nie może spłacić długu, więc kasa rozwiązuje umowę i proces śmieciarki kończy się. Drugi kierowca spłaca dług i pracuje dalej. Rozliczenia odbywają się 2 razy dziennie.

### Test 7 – Zgodność rozliczeń kasy

**Cel:** sprawdzenie, że żadna informacja od pracowników nie ginie.
**Oczekiwany wynik:** suma kwot wypłaconych przez kasę każdemu kierowcy jest równa sumie cen wszystkich posortowanych odpadów tego kierowcy (wyliczonej z logów pracowników).

### Test 8 – Test obciążeniowy

**Cel:** sprawdzenie stabilności przy dużej liczbie procesów.
**Parametry:** maksymalne dopuszczalne S, minimalne czasy Ti.
**Oczekiwany wynik:** brak zakleszczeń, brak przekroczenia limitu procesów (próba podania S > S_MAX kończy się komunikatem o błędzie walidacji). Symulacja kończy się poprawnie, a wszystkie zasoby IPC zostają usunięte
