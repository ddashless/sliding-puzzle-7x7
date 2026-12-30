# 7x7 sliding puzzle: 654 moves are always enough

One move slides one tile into the empty cell. The solved position has the empty cell in the bottom right corner. There are 48 tiles.

| Metric | Bound | Previously listed | Here | Proof | In Lean 4 |
|---|---|---|---|---|---|
| Single-tile moves | upper | 693 | **654** | [single-tile-moves/PROOF.md](single-tile-moves/PROOF.md) | no |

The listed values are the ones in the [God's Algorithm table](https://www.speedsolving.com/wiki/index.php/God%27s_Algorithm) of the speedsolving.com wiki. We have no new lower bound; the listed one is 352.

**Status.** Every step was searched in full by two separately written sets of programs, on top of the 6x6 bound. This is a computer proof. Nobody outside has reviewed it. The programs and this text were written with an AI system. Nothing here is checked in Lean.

**The bound relies on two results that are not proved in this repository:**

- the 6x6 puzzle can always be solved in 366 moves, from our repository [sliding-puzzle-6x6](../../../sliding-puzzle-6x6);
- that one relies in turn on the published bound of 182 moves for the 5x5 (Johan de Ruiter, see [Credits](#credits)), which was not rerun.

If one of these numbers were wrong, the bound would fall with it.

| Step | Moves | Evidence |
|---|---|---|
| Second part: the rest of the top row and left column, then the 6x6 that is left | 540 in total | complete search. The second program allows 542 here and lists every position that needs more care |
| First part: tiles for cells 0, 1, 2, 7, 14, then the second part | 658 in total | complete search on top of the 540. Repeated in full by the second program, joined with its list |
| The same with the 6x6 at 366 instead of 370 | **654** in total | follows from the 658 |

- `python3 check_logs.py`, run in `single-tile-moves/`, checks in under a minute that the saved logs cover the whole list of cases, with nothing left open. It does not repeat the search.

## Credits

Names are the ones shown on the pages. None of these people took part in this work or has reviewed it.

- **The 5x5 bound of 182**, which the bound here rests on, is by **Johan de Ruiter**, as credited by Ben Whitmore in a comment on [OEIS A087725](https://oeis.org/A087725). The argument is in a comment in the forum thread ["5x5 sliding puzzle can be solved in 205 moves"](http://forum.cubeman.org/?q=node/view/559). The copy of that page we could read shows no author on its comments.
- **Ben Whitmore** started that thread, with a 5x5 bound of 205 (the author name is from the forum's list of topics).
- **The stage maxima for the 6x6 and 7x7** are in the same thread, computed in 2016, with no author shown: 111 and 89 for the 6x6, and 84, 101 and 126 for the 7x7. With the 182 they add up to the listed 693. The wiki page names no source for it. The 89, 84 and 101 were used here to test our program.
- **Ideas taken from that thread**: starting each stage from the number of moves still needed for each final place of the empty cell, using the mirror image, and joining two stages into one. It describes them for the 5x5.

The search for the bad combinations and all programs were made for this project. No code or tables were copied.
