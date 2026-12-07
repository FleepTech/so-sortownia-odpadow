# Makefile – Sortownia odpadów (Temat 7)
# Kompilacja: make
# Sprzątanie: make clean
# Usunięcie pozostałych struktur IPC użytkownika: make clean-ipc

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -g
LDFLAGS =

# Każdy plik .c poza ipc.c to osobny program (dyspozytor, smieciarka, ...).
WSPOLNE   = ipc.o
PROGRAMY  = $(filter-out ipc,$(basename $(wildcard *.c)))

.PHONY: all clean clean-ipc

all: $(WSPOLNE) $(PROGRAMY)

%.o: %.c common.h
	$(CC) $(CFLAGS) -c $< -o $@

$(PROGRAMY): %: %.o $(WSPOLNE)
	$(CC) $(LDFLAGS) $^ -o $@

clean:
	rm -f *.o $(PROGRAMY) raport.txt podsumowanie.txt

# Usuwa wszystkie segmenty, semafory i kolejki należące do bieżącego użytkownika
# (przydatne po awaryjnym przerwaniu symulacji).
clean-ipc:
	@for id in $$(ipcs -m | awk -v u=$$USER '$$3==u {print $$2}'); do ipcrm -m $$id; done
	@for id in $$(ipcs -s | awk -v u=$$USER '$$3==u {print $$2}'); do ipcrm -s $$id; done
	@for id in $$(ipcs -q | awk -v u=$$USER '$$3==u {print $$2}'); do ipcrm -q $$id; done
	@echo "Usunięto struktury IPC użytkownika $$USER"
