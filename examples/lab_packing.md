# Lab: 2D Bin Packing And Cutting Stock

## Goal

Pack twelve rectangular parts onto as few identical 10-by-10 sheets as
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

The demo uses 24 fixed-length, 256-state genes for 12 parts:

- Genes 0..11 are placement priorities, one per part. Lower values go first;
  equal values are ordered by part ID.
- Genes 12..23 are rotation choices. Values below 128 prefer the original
  orientation; values 128..255 prefer a 90-degree rotation.

These are integer random keys, not a list of part IDs. Sorting priorities
always yields a complete permutation of the parts. Crossover cannot duplicate
or omit a part, and mutation does not need a repair step. The standard engine
operators can therefore be used directly.

If only one orientation can fit an empty sheet, the decoder enforces that
orientation. Callers may disable rotation through the `BinPacking` constructor.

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

For the supplied parts:

```text
total part area = 172
sheet area      = 100
area lower bound = ceil(172 / 100) = 2 sheets
```

Any feasible two-sheet packing therefore proves an optimal sheet count, with
28 area units unused. `hasReachedSolution()` stops the run when this bound is
reached. It does not claim that the secondary objective is optimal.

The area bound can be unattainable: two 2-by-2 squares cannot share a 3-by-3
sheet even though their total area is only 8. A run that does not reach the
bound stops at its evaluation budget without an optimality certificate.

## Experiments

Compare several seeds before judging a parameter choice:

```sh
./sweep_runs.sh B /tmp/packing-seeds 1 2 3 4 5 -- --population 24 --trials 1200
./GA B --seed 7 --population 24 --trials 1200 --mutation 0.01 --report-json /tmp/packing-low.json
./GA B --seed 7 --population 24 --trials 1200 --mutation 0.10 --report-json /tmp/packing-high.json
```

Record sheets used, evaluations, and whether the lower bound was reached.
Early success can occur in generation zero; that is a valid result, not a
missing evolution trace. Use a smaller population or a harder part list to
observe longer searches.

Questions:

- How often does the initial population already contain a two-sheet layout?
- Do higher mutation rates improve success across seeds?
- What changes when rotation is disabled?
- Can a different split rule improve results without changing the GA engine?
- How does the identity-priority baseline compare to evolved candidates?

## Custom Instances And Limits

The example class accepts custom instances in C++:

```cpp
BinPacking problem(12, 8, {{6, 4}, {3, 8}, {4, 4}, {2, 3}}, true);
auto settings = problem.recommendedSettings();
settings.useFixedRandomSeed = true;
settings.randomSeed = 123;
Population engine(settings, problem);
auto result = engine.execute(true);
```

The `B` CLI mode uses the built-in instance. File-based packing inputs are
not implemented. Dimensions must be positive integers, and each part must fit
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

The example unit tests verify a known two-sheet layout, rotation and rejection
rules, bounds, non-overlap, part conservation after variation, reproducible runs,
and the early solution hook. CLI tests also exercise mode `B`.
