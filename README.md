# Efficient Scrabble Solver

A solver for a single Scrabble move: given the board, the player's tiles and a word list, it tries to find the move with the highest score. The project contains the data model, a test that checks any solver against the rules, and a benchmark for measuring its performance.

## Layout

```
model/                  data model and solver interface
tests/
  test.c                checks the move of every input against the rules and its points
  bench.c               solves every input once, for measurements with perf
  inputs.c, inputs.h    loads the binary inputs file
  check_rules/          rule check (rules), score calculation (score) and shared board logic (board)
  gen_input/            converter from text inputs to the binary inputs file for less overhead when loading for the bench marking
  inputs/               test inputs as text files
    words/              word lists
```

## Model

A solver implements the function declared in `model/solver.h`:

```c
struct output solve(const struct scrabble *input);
```

The input (`model/input.h`) contains the player's tiles, the word list and the board. The output (`model/output.h`) contains the placed tiles and the points of the move.

The board is addressed as `squares[x][y]`, with `x` as the column and `y` as the row, both from 0 to 14. A joker on the player's rack has the character `?`. Once placed, it carries the letter it stands for in lower case and weight 0.

## Usage

Create your solver in `solvers/` and test them by `make test SOLVER=<path>` or copy them to solver.c which is the default solver for make. For benchmarking use `make bench` which first benchmarks the loading of the binary input and then benchmarks the loading + solving. Therefore the differnce between these two measurements will be the `solve` overhead which is the measurement of interest.

```
make test SOLVER=path/to/solver.c     # check the solver against the rules
make bench SOLVER=path/to/solver.c    # measure it with perf, only if the test succeeds
make clean
```

`SOLVER` defaults to `solver.c` in the project root. `CFLAGS`, `PERF_EVENTS` and `PERF_REPEAT` (number of perf runs, default 100) can be overridden, for example `make bench CC=clang CFLAGS="-Wall -O3 -march=rocketlake"`.

`make test` prints `PASS` or `FAIL` with the reason for every input and returns a failure exit code if any input fails. The rules that are checked are described in [RULES.md](RULES.md).

## Inputs

Every file in `tests/inputs/` is one input:

```
# A comment, lines starting with '#' are ignored.
words: enable
tiles: AEINRS?
board:
...............
...............
.......CAT.....
(15 rows of 15 characters)
```

`words` names a word list in `tests/inputs/words/`, which contains one word per line in uppercase. `tiles` lists up to seven tiles, with `?` for a joker. On the board, `.` is an empty square, an uppercase letter is a regular tile, and a lowercase letter is a placed joker. The letter weights of the English edition and the standard board multipliers are added during conversion (`tests/gen_input/convert.c`).

`enable.txt` is the ENABLE word list with about 173,000 words, which is in the public domain. `small.txt` and `tiny.txt` are short lists for inputs whose possible moves have to be controlled exactly.

## Binary inputs file

Before testing, `make` converts all text inputs into `build/inputs.bin`, which the test and the benchmark map into memory with `mmap`. This keeps parsing out of the measured program. The file is regenerated whenever an input, a word list or the converter changes. After deleting an input, run `make clean`.

Each word list is stored only once, and inputs that use the same list share it. The file stores the structs of the model directly, so it is only valid on the platform that created it. It is therefore not committed. Its layout is described in `tests/gen_input/inputs_format.h`.

## Measuring

`make bench` runs `perf stat -r 100` twice:
- `bench load` only loads the inputs and shows the costs that are not part of the solver.
- `bench solve` loads the inputs and calls `solve` once for each.