# Sortownia odpadów – Temat 7 (Systemy operacyjne 2026/2027)

Autor: Filip Hebda, 158063

Symulacja sortowni odpadów na procesach (`fork()` + `exec()`) z użyciem
mechanizmów System V IPC: pamięci dzielonej, semaforów i kolejki komunikatów,
oraz sygnałów. Pełny opis zadania i testów: `HEBDA_FILIP_158063_opis_SORTOWNIA.md`.

## Struktura

| Plik        | Zawartość |
|-------------|-----------|
| `common.h`  | typy odpadów i cennik, parametry, struktura pamięci dzielonej, semafory, komunikaty |
| `ipc.c`     | tworzenie/dołączanie/usuwanie IPC, semafory, bufory taśm, logowanie, czas symulacji, obsługa błędów |
| `dyspozytor.c` | proces główny: parametry, limit procesów, uruchamianie procesów, sprzątanie |
| `Makefile`  | kompilacja wszystkich programów, `make clean`, `make clean-ipc` |

## Kompilacja (torus.uck.pk.edu.pl)

```sh
make
```

## Uruchomienie

```sh
./dyspozytor -h                 # lista parametrów i wartości domyślnych
./dyspozytor S=10 K=20 Mt=80    # parametry w postaci NAZWA=wartość
```

Po awaryjnym przerwaniu symulacji pozostałe struktury IPC można usunąć:

```sh
make clean-ipc
```
