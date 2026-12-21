CFLAGS ?= -std=c11 -Wall -Wextra -g
SOLVER ?= solver.c

HEADERS = $(wildcard model/*.h tests/*.h)

.PHONY: test clean

# The solver under test can be replaced: make test SOLVER=path/to/solver.c
test: $(SOLVER) tests/test_rules.c tests/rules.c tests/score.c tests/board.c $(HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) -I. $(filter %.c,$^) -o build/test_rules
	./build/test_rules

clean:
	rm -rf build
