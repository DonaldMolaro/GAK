# Lab: 2D Bin Packing And Cutting Stock

## Goal

Pack 22 rectangular parts onto as few identical 20-by-20 sheets as
possible. Learn how a GA can search construction decisions while a deterministic
decoder guarantees feasibility.

Build from the repository root, then run from `examples/`:

```sh
make
cd examples
./GA B --seed 1 --report-json /tmp/packing.json --report-csv /tmp/packing.csv
```

Open `viewer.html` in a browser and load `/tmp/packing.json`. Use the generation
slider to inspect layouts. Each part keeps its color and number across
generations; `R` marks a 90-degree rotation. Hatched areas are unused stock.

## Representation

The demo uses 44 fixed-length, 256-state genes for 22 parts:

- Genes 0..21 are placement priorities, one per part. Lower values go first;
  equal values are ordered by part ID.
- Genes 22..43 are rotation choices. Values below 128 prefer the original
  orientation; values 128..255 prefer a 90-degree rotation.

These are integer random keys, not a list of part IDs. Sorting priorities
always yields a complete permutation of the parts. Crossover cannot duplicate
or omit a part, and mutation does not need a repair step. The standard engine
operators can therefore be used directly.

If only one orientation can fit an empty sheet, the decoder enforces that
orientation. `--no-rotation` (or the `BinPacking` constructor's `allowRotation`
argument) turns rotation off; the rotation genes are then ignored.

## Feasible Layout Decoder

For each part in priority order:

1. Search existing sheets and their free rectangles in a deterministic order.
2. Place the part at the first fitting region's top-left corner.
3. Open another stock sheet if none of the existing regions fits.
4. Split the occupied region into a right-hand remainder of the part's height
   and a full-width remainder below it, omitting empty regions.

The free regions stay disjoint, so bounds and non-overlap are preserved for
every genome. Each split corresponds to guillotine cuts across its current
region. The decoder performs first-fit construction; it does not search every
possible geometric placement or split direction.

Study [binpacking.hh](binpacking.hh) and [binpacking.cc](binpacking.cc).
`decode()` returns positioned rectangles and per-sheet used areas; fitness,
text output, and JSON visualization all use the same decoding operation.

## Objective And Optimality Certificate

The engine minimizes:

```text
sheet_count + 0.5 * (used_area_on_last_sheet / sheet_area)
```

The fractional term breaks ties by preferring less material on the last
sheet, encouraging consolidation onto earlier sheets. It can never outweigh
one extra sheet. Total unused area is fixed once sheet count is fixed, so it
would provide no additional guidance by itself.

For the built-in parts:

```text
total part area  = 1137
sheet area       = 400
area lower bound = ceil(1137 / 400) = 3 sheets
```

Any feasible three-sheet packing therefore proves an optimal sheet count, with
63 area units unused. `hasReachedSolution()` stops the run when this bound is
reached. It does not claim that the secondary objective is optimal.

The instance was made by cutting three 20-by-20 sheets into pieces with
straight end-to-end cuts and removing two small pieces, so a three-sheet
layout exists. It is rarely found by chance: random layouts need four sheets.

The area bound can be unattainable: two 2-by-2 squares cannot share a 3-by-3
sheet even though their total area is only 8. A run that does not reach the
bound stops at its evaluation budget without an optimality certificate.

## Experiments

Compare several seeds before judging a parameter choice:

```sh
./sweep_runs.sh B /tmp/packing-seeds 1 2 3 4 5 6 7 8 9 10 -- --population 24 --trials 1200
./GA B --seed 7 --population 24 --trials 1200 --mutation 0.01 --report-json /tmp/packing-low.json
./GA B --seed 7 --population 24 --trials 1200 --mutation 0.10 --report-json /tmp/packing-high.json
./GA B --seed 7 --no-rotation --report-json /tmp/packing-fixed.json
./GA B --seed 7 --data data/packing_small.parts --report-json /tmp/packing-small.json
```

Record sheets used, evaluations, and whether the lower bound was reached. For
reference, a 10-seed check (seeds 1 to 10) gave:

| Settings | Bound in generation 0 | Bound reached | Generations (median) |
|---|---|---|---|
| defaults (population 100, 12,000 trials) | 0 / 10 | 10 / 10 | 22 |
| population 24, 1,200 trials, mutation 0.01 | 0 / 10 | 3 / 10 | budget |
| population 24, 1,200 trials, mutation 0.10 | 0 / 10 | 4 / 10 | budget |
| defaults with `--no-rotation` | 4 / 10 | 10 / 10 | 2 |

`data/packing_small.parts` is the earlier 12-part demo on 10-by-10 sheets. Its
random layouts usually fit on the two-sheet bound already, so the run stops in
generation zero: a valid result, but one with nothing left to evolve.

Questions:

- Why does turning rotation off make this instance easier, not harder?
- Do higher mutation rates improve success across seeds?
- How often does the initial population already contain a four-sheet
  layout, and how far is it from three?
- Can a different split rule improve results without changing the GA engine?
- How does the identity-priority baseline compare to evolved candidates?

## Custom Instances And Limits

Mode `B` reads a parts file with `--data`: a `sheet WIDTH HEIGHT` line, then
one `WIDTH HEIGHT [COUNT]` line per part type, with `#` comments:

```text
sheet 10 10
6 4 2      # two 6 x 4 parts
3 2
```

`data/packing_tight.parts` holds the built-in instance and
`data/packing_small.parts` the 12-part one. The class also accepts custom
instances in C++:

```cpp
BinPacking problem(12, 8, {{6, 4}, {3, 8}, {4, 4}, {2, 3}}, true);
auto settings = problem.recommendedSettings();
settings.useFixedRandomSeed = true;
settings.randomSeed = 123;
Population engine(settings, problem);
auto result = engine.execute(true);
```

Dimensions must be positive integers, and each part must fit
an empty sheet in at least one permitted orientation. The two-gene encoding
supports up to 1024 parts within the engine's 2048-gene limit.

This is a zero-kerf, identical-sheet, rectangular guillotine model. Real cutting
stock may need saw width, grain direction, defects, trim margins, quantities,
multiple sheet sizes, and cut sequencing. The current report shows placements,
not a machine-ready cutting program. The decoder's fixed split rule also
restricts the layouts the GA can discover.

## Checks

```sh
make -C examples course-check
./check_labs.sh packing
```

The example unit tests verify a known two-sheet layout of the 12-part instance,
the parts-file reader and its errors, rotation and rejection rules, bounds, non-overlap, part conservation after variation, reproducible runs,
and the early solution hook. CLI tests also exercise mode `B`.
