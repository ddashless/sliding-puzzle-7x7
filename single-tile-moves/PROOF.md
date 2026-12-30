# The 7x7 sliding puzzle needs at most 654 moves

Each search below was run in full, and a second set of programs repeated it in full, see [Separate recheck](#separate-recheck). The 6x6 bound of 366 is proved in our repository for the 6x6, on top of the published 5x5 bound of 182, which was not checked. Nobody outside has reviewed this, and it is not in Lean.

## Conventions

Cells are numbered row by row from 0. "Tile 7" means the tile whose place is cell 7. The solved position has the empty cell in the bottom right corner. The colour of a cell is (row + column) mod 2, and that corner is even on every square board.

Every move changes the colour of the empty cell. So the number of moves in any solution is even if the empty cell starts on an even cell, and odd otherwise. A bound of T (even) for all positions therefore gives T-1 when the empty cell is on an odd cell. Each stage below uses this: its search starts from every possible final place of the empty cell, with the number of moves that the later stages may still need from there.

## Joining two stages

Solve a set S1 of tiles first, then a set S2, then the smaller square that is left.

1. A complete breadth-first search gives d1, the exact number of moves to finish S1, for every placement of the S1 tiles and the empty cell.
2. A second one gives D2, the exact worst total for S2 and everything after it, for every placement of the S2 tiles and the empty cell with S1 solved.
3. Adding the two maxima gives a bound, but a poor one. Take a target T below that sum. For every S1 state, follow one shortest way to finish S1. It carries every placement of the S2 tiles to a known S2 state. If d1 + D2 is at most T, that position is settled. Otherwise it is a *bad combination*.
4. Only S1 states with d1 + max D2 > T can have bad combinations. All of those states were gone through, and all their bad combinations were listed.
5. Each bad combination was then given another way to finish S1, not always a shortest one, for which its length plus D2 is at most T.

When every bad combination has such a way, T is a bound for every position. The other ways are found by a random search. That does not weaken the proof: a way that was found is a solution length by itself, and a combination without one is counted as open. The proof needs the two tables to be right and the list to be complete.

## The searches

**Second part.** Tiles 0, 1, 2, 7, 14 are already in place. S1 is tiles 3, 4, 5, 6. S2 is tiles 21, 28, 35, 42. A 6x6 puzzle is left, which takes at most 370 moves. (It is now 366, see the end of this section.)

| | |
|---|---|
| S1 states, all visited | 130,320,960, maximum 102 |
| S2 states, all visited | 78,960,960, maximum total 462 |
| Sum of the maxima | 564 |
| Target | 540 |
| S1 states that can have bad combinations (d1 at least 79) | 4,733,980 |
| Bad combinations | 694,092,693 |
| Left open by the main run | 3,467 |
| Left open after the longer searches | 0 |

So the second part takes at most 540 moves from an even cell, and at most 539 from an odd cell.

**First part.** Tiles 0, 1, 2, 7, 14. One complete breadth-first search over all 10,068,347,520 placements starts at 540 for every even final cell of the empty cell and at 539 for every odd one. Its maximum is 658 ([logs/seven-first-stage-658.log](logs/seven-first-stage-658.log), program `six.cpp`). So 658 moves are enough for every position. Adding two separate maxima would give a weaker bound: 120 + 540 = 660, because the 120 counts one extra move for odd cells instead of one fewer.

**From 658 to 654.** This gives every 7x7 position a solution whose first moves lead to a 6x6 puzzle, such that those moves plus the most that the 6x6 can need, 370 (369 from an odd cell), are at most 658. With 366 (365 from an odd cell) the same solutions take at most 654. This holds for both the first proof and its recheck.

As a further check of this rule, the first stage was searched again from 538 (537 from an odd cell) for the last two stages, as if the 6x6 bound were 368. It gives 656 (`logs/seven-first-stage-656.log`).

## Checks of the first program

- `t.cpp`, a separate program for single stages, agrees with three published maxima. Our figures count one extra move when the empty cell ends on an odd cell, so each can be up to 1 higher: 89 for the left column of the 6x6 (published 89), 84 for the tiles of cells 0 to 2 of the 7x7 (84), and 102 for cells 3 to 6 (101). The last one fits but is not an exact match. For the 3x3 it finds all 181,440 states and the known maximum of 31. See [logs/stage-checks.log](logs/stage-checks.log).
- `hist.cpp`, which uses the same code as `t.cpp`, counts the states at every distance ([logs/stage-histograms.log](logs/stage-histograms.log)). Its counts give the same size for the list of S1 states as `pair2.cpp`: 4,733,980.
- On the 4x4, `brute4.cpp`, which shares no code with `pair2.cpp`, finds the exact worst total for seven tiles in all 518,918,400 states. 5,773 states need more than 88. With target 88, `pair2` left every one of them open, under two different splits, and again when it was given only those states. So it never claimed a solution that does not exist. See [logs/check4x4.log](logs/check4x4.log). It also left many solvable states open there. That is a weakness of the random search on a small board, not an error.
- `check_logs.py` confirms that the slices in the main log follow each other without a gap up to the end of the list, that the open counts add up, that each longer search started from exactly what the one before left open, and that the last one left nothing.

## Separate recheck

The programs in `recheck/` were written separately, in the same project and with the same AI system, so this is not an outside review. No code, proof or method notes of the first set were read. Its author was given the claims, the tile lists, the bounds 120 and 540, the numbers of moves still needed for each empty cell and the memory size, and later the target 658. The project's notes also showed them the results, the titles of the general methods and that one sum of stages wasted two moves. They also take the 6x6 bound of 370 as given.

This run does not prove the 540 by itself. It goes straight for the total of 658:

1. Every second-part position that was not settled at 542 moves is listed (2,715,815), and with the empty cell at cell 9 every one that was not settled at 540 (881,524). Cell 15 is the mirror image of cell 9.
2. All 12,171,419 first-part positions with a total of 641 or more were joined with a list of 4,319,864 second-part positions. Each listed position counts with the best solution found for it. None is above 658 (`recheck/logs/join7-658-final.log`).

The list in step 2 was first made from an earlier run of step 1. Step 1 was then run again with the final program. It listed 348,705 positions that the first list did not have: 16,980 with the empty cell at 9 or 15, which the run at 540 covers, and 331,725 others. Longer searches solved 331,723 of these within 542 (`recheck/logs/walk7-542-diff.log`). The last 2 were added to the list, and the join was run again.

The first stage alone, started from 540 and 539, gives 658 here as well (`recheck/logs/7a.log`).

**Test on a known case.** On the 4x4 with five tiles, where all 5,765,760 positions are known exactly, the program listed every position above each target tried, and no value it gave was below the exact one (`recheck/known4.sh`).

**Versions.** Every step was run with the programs here (`final658.sh`, `diff542.sh`; `join.cpp` built with `-DKK=20000` for the final join). Some of the lower values in the list come from longer searches in between that are not included. `seven658.sh`, `all658.sh`, `improve.sh` and `rest658.sh` show how the first list was made.

The scripts keep their tables in a folder `tmp`, with a subfolder `tmp/c`, next to them, and expect the built programs there.

## Running it again

The programs need a processor with AVX2 and BMI2.

```
g++ -O3 -march=native -fopenmp search/pair2.cpp -o pair2
sh search/run7.sh 540 0     # 46 minutes on 4 cores
```

A longer search on what is left open takes the open file of the step before:

```
REDO=<open file> OPEN=<new open file> MAXW=<tries> ./pair2 7 0,1,2,7,14 370 540 0 0 <split>
```

With P = `3,4,5,6/21,28,35,42`, Q = `3,4,5,6,21/28,35,42`, R = `3,4,21,28/5,6,35,42`, S = `3,4,21/5,6,28,35,42` and U = `5,6,35,42/3,4,21,28`:

| Steps | Splits in order | Tries |
|---|---|---|
| 1 to 5 | R S Q P U | 30000 |
| 6 to 10 | R S Q P U | 60000 |
| 11 to 14 | P Q P Q | 200000 |
| 15, 16 | P Q | 2000000 |
| 17, 18 | P Q | 5000000 |
| 19 | P | 50000000 |

Step N reads the open file N-1 and writes N. From step 11 on, the log keeps only the result lines. The first part:

```
g++ -O3 -march=native -fopenmp search/six.cpp -o six
./six 7 540 0,1,2,7,14     # the 658
./six 7 538 0,1,2,7,14     # the 656
```

The random search depends on its settings and on the number of cores, so the numbers of open combinations in between can differ. The number of bad combinations can also differ, because it depends on which shortest way is followed. The numbers of states and the maxima must be the same.

The tests:

```
g++ -O3 -march=native -fopenmp search/t.cpp -o t && ./t
g++ -O3 -march=native -fopenmp search/hist.cpp -o hist && ./hist 7 - 0,1,2,7,14
g++ -O3 search/brute4.cpp -o brute4 && ./brute4 88
KEEP=5 MAXW=200 NP=1000 OPEN=o4.txt ./pair2 4 - 32 88 0 0 0,1,2,3/4,8,12
python3 search/cmp4.py o4.txt
```
