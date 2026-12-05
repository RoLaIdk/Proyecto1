CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -O2 -Iinclude
SRC     = src/patient.c src/pq.c src/pq_heap.c src/pq_array.c src/pq_list.c src/pq_fifo.c \
          src/hash.c src/sim.c
LIBS    = -lm

all: triage

triage: $(SRC) src/experiment.c src/main.c
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

test_all: $(SRC) tests/test_all.c
	$(CC) $(CFLAGS) -o $@ $^

test: test_all
	./test_all

# Un solo comando regenera los resultados experimentales.
experiment: triage
	mkdir -p results
	./triage experiment results 42

clean:
	rm -f triage test_all

.PHONY: all test experiment clean
