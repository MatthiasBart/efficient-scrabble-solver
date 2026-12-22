# Rules

`make test` checks the move a solver returns for each input in two steps. First, `find_rule_violation` in `tests/check_rules/rules.c` checks the placed tiles against the rules. If the move is valid, `calculate_score` in `tests/check_rules/score.c` calculates its points, which have to match `output.points`.

## Placement rules

The rules are checked in this order. The first violation is reported with the message given here.

| Rule | Message |
|---|---|
| At most 7 tiles are placed. | more than 7 tiles are placed |
| Every placed tile comes from the player's rack, and each rack tile is used at most once. A placed tile has to match a rack tile in letter and weight, or use a joker: then it carries the letter it stands for and weight 0. A placed tile may not be `?` or empty. | placed tile is not available |
| Every tile lies on the board and on an empty square, and no two tiles share a square. | tile is outside of the board or on an occupied square |
| All tiles lie in one row or one column. | tiles are not in one row or column |
| Together with the tiles already on the board, the placed tiles form one word without gaps. | tiles do not form one contiguous word |
| On a non-empty board, at least one placed tile is next to a tile that is already on the board. | move does not touch an existing tile |
| On an empty board, at least two tiles are placed. | first move has fewer than two tiles |
| On an empty board, one tile covers the center square (7, 7). | first move does not cover the center |
| The main word and every cross word are in the input's word list. | formed word is not in the word list |

The main word is the word along the row or column of the placed tiles. A cross word is formed where a placed tile touches existing tiles at a right angle to the main word. A single letter is not a word.

A move without placed tiles is always valid, even if a move would have been possible.

## Score

The points of a move are the sum of the points of the main word and all cross words:
- A word scores the sum of its letter weights, multiplied by its word multipliers.
- Letter and word multipliers only count for tiles placed in this move. Multipliers under tiles that were already on the board are ignored.
- If a new tile is part of several words, its square's multipliers apply in each of them.
- A joker has weight 0.
- Placing all 7 tiles earns 50 bonus points.
- A move without placed tiles scores 0 points.

## Tests only check correctness

The test does not check whether a move is the best one. A solver that always returns an empty move, or a valid move with fewer points than possible, passes the test.
