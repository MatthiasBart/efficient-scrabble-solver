CFLAGS ?= -std=c11 -Wall -Wextra -O3 -g
SOLVER ?= solver.c
PERF_EVENTS ?= -e cycles:u -e instructions:u
PERF_REPEAT ?= 100

INPUTS = build/inputs.bin
TEXT_INPUTS = $(wildcard tests/inputs/*.txt)
WORD_LISTS = $(wildcard tests/inputs/words/*.txt)
HEADERS = $(wildcard model/*.h tests/*.h tests/check_rules/*.h tests/gen_input/*.h)
CHECKS = tests/check_rules/rules.c tests/check_rules/score.c tests/check_rules/board.c

.PHONY: test bench clean

# The solver under test can be replaced: make test SOLVER=path/to/solver.c
test: build/test $(INPUTS)
	./build/test $(INPUTS)

# Measures only if the test succeeds; "load" shows the costs of loading the inputs.
bench: test build/bench
	perf stat -r $(PERF_REPEAT) $(PERF_EVENTS) ./build/bench load $(INPUTS) >/dev/null
	perf stat -r $(PERF_REPEAT) $(PERF_EVENTS) ./build/bench solve $(INPUTS) >/dev/null

build/test: $(SOLVER) tests/test.c tests/inputs.c $(CHECKS) $(HEADERS) | build
	$(CC) $(CFLAGS) -I. $(filter %.c,$^) -o $@

build/bench: $(SOLVER) tests/bench.c tests/inputs.c $(HEADERS) | build
	$(CC) $(CFLAGS) -I. $(filter %.c,$^) -o $@

build/convert: tests/gen_input/convert.c $(HEADERS) | build
	$(CC) $(CFLAGS) -I. $(filter %.c,$^) -o $@

$(INPUTS): build/convert $(TEXT_INPUTS) $(WORD_LISTS)
	./build/convert $@ tests/inputs/words $(TEXT_INPUTS)

build:
	mkdir -p build

clean:
	rm -rf build
