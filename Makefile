CC=gcc
CFLAGS=-O2 -Wall -Wextra -pthread

.PHONY: all clean testes

all:
	$(CC) $(CFLAGS) src/deadlock.c -o deadlock
	$(CC) $(CFLAGS) src/justica.c -o justica

clean:
	rm -f deadlock justica

testes:
	python3 geradores/tarefas.py --cenario A
	./deadlock entradas/recursos.csv entradas/tarefas.csv --estrategia solicitacao --barreira --timeout 5
	python3 geradores/tarefas.py --cenario B
	./deadlock entradas/recursos.csv entradas/tarefas.csv --estrategia global --timeout 5
	python3 scripts/validar_grupo4.py resultados/eventos.csv
