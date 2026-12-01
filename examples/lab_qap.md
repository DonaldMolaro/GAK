# Lab: Quadratic Assignment And Hybrid Genetic Search

## The Problem

Assign n facilities to n locations, one facility per location. Facilities
exchange material or messages, and locations have pairwise transport costs.
Choose a permutation p that minimizes:

```text
cost(p) = sum over all i,j of flow[i][j] * distance[p[i]][p[j]]
```

Both directions and diagonal entries count. For symmetric matrices an edge
appears twice; do not divide by two when comparing reference objective values.
The general quadratic assignment problem (QAP) is NP-hard. The CLI defaults to
a generated 36-facility grid instance for observing convergence; the library
also retains a small eight-facility instance as an exact correctness oracle.
Load published instances to study a broader range of QAP structure.

## Run Plain And Hybrid Search

Build with `make` from the repository root. From `examples/`:

```sh
./GA P --seed 7 --report-json /tmp/qap-plain.json
./GA P --seed 7 --local-search 50 --report-json /tmp/qap-hybrid.json
```

The default is plain GA: `--local-search 0`. Each gene p[i] is the location
assigned to facility i. Initialization shuffles a permutation, order crossover
preserves it, and mutation swaps locations between facilities. Arbitrary
gene replacement would create duplicate locations, so the default symbolic
mutation is not used.

The larger default uses 200 individuals and a budget of 100,000 fitness
evaluations. For example, seed 7 with 50 local probes per child produced 999
generation snapshots in a validation run, improving from 6,576 to 2,304; the
known optimum for instance seed 42 is 1,926. That run exhausted its budget,
with a remaining 19.63% gap, rather than falsely declaring success. This is one
run, not an aggregate performance claim, and runtime depends on the machine.

Control problem size and problem generation independently from search randomness:

```sh
./GA P --facilities 16 --seed 7 --local-search 50 --report-json /tmp/qap16.json
./GA P --facilities 49 --instance-seed 42 --seed 7 --local-search 50 --trials 200000 --report-json /tmp/qap49.json
```

`--seed` controls the GA; `--instance-seed` controls the shuffled facility flow
matrix. The latter defaults to 42, so changing the GA seed still solves the
same problem. Neither generation flag may be combined with `--data`.

Generated instances use integer Manhattan distances on a grid. Positive flows
join neighboring grid locations under a hidden shuffled assignment. Every
pair of distinct locations has distance at least one, so the sum of all flow
entries is a lower bound. The hidden assignment attains this bound by placing
all positive flows at distance one. The solver therefore knows a proven
optimum without receiving the reference assignment. These deliberately
structured instances are useful for demonstrations; they do not represent all
forms of QAP benchmark difficulty. Non-square sizes use a partially filled
last grid row.

With a positive local-search budget, each child is improved after random
mutation. The search scans facility pairs in deterministic order, accepts the
first strictly improving swap, and restarts the scan. It stops when a complete
scan finds no improvement or the probe budget is exhausted. This is a hybrid
GA, also called a memetic algorithm. It can still become trapped at a local
optimum.

Initialization is unchanged between plain and hybrid runs. Local search draws
no random numbers. Fixed seeds reproduce each configuration, though populations
will diverge once local improvements change selection.

## Verify Correctness Before Measuring Performance

The separate small problem used in unit tests has eight facilities, a hand-authored symmetric flow
matrix, and Manhattan distances on a four-by-two location grid. It is a local
teaching instance, not a published QAPLIB benchmark.

The unit tests enumerate all 8! = 40,320 assignments and establish an exact
minimum of 180. One minimizing permutation, using one-based locations, is:

```text
facility: 1 2 3 4 5 6 7 8
location: 1 2 3 4 8 7 6 5
```

The small problem stops when that reference cost is reached. Other tests verify
swap deltas against full rescoring on every permutation of an asymmetric
three-facility instance with nonzero diagonals, operator feasibility, malformed
input rejection, and deterministic runs.
Generated two-, five-, and six-facility instances are also checked against
exhaustive search to validate their optimum certificates, including partial
grid rows. Generated eight-facility instances (`--facilities 8`) differ from
the hand-authored test instance and do not share its reference cost of 180.

## Load Benchmark Data

The [QAPLIB collection](https://qaplib.mgi.polymtl.ca/) supplies benchmark
instances, reference assignments, objective values, and bounds. No third-party
benchmark data is bundled or downloaded automatically. Obtain an instance
from its source, check its provenance and reference status, then run:

```sh
./GA P --data /path/to/instance.dat --seed 1 --population 100 --trials 20000
./GA P --data /path/to/instance.dat --seed 1 --population 100 --trials 20000 --local-search 100
```

The whitespace-separated format is:

```text
n
n*n entries of matrix A (interpreted as flow)
n*n entries of matrix B (interpreted as distance)
```

The objective is exactly `sum A[i][j] * B[p[i]][p[j]]`. Matrix names in
QAPLIB descriptions may differ; retain the file's matrix order when checking
a supplied permutation. The loader accepts nonnegative integer entries and
2..2048 facilities. It rejects truncated matrices, trailing data, negative
entries, and a conservative objective bound above 2^53-1, so integer costs
remain exact when passed to GAK's double-valued fitness interface.

A supplied local fixture demonstrates loading without network access:

```sh
./GA P --data data/qap_tiny.dat --seed 1 --qap-target 29
```

For that asymmetric two-facility fixture, the identity costs 29 and the swap
costs 41. Loaded files have no stop target unless `--qap-target N` is supplied.
The engine treats this as a requested threshold, not an independently verified
optimality certificate. Reaching a published best-known cost does not prove
optimality unless the reference establishes it. Below-target costs are also
accepted, since a best-known reference may be improved.

## Account For The Extra Work

Transport cost takes O(n^2) to compute. A swap delta can be computed in O(n),
including directed flows, directed distances, and self costs.

The terminal and JSON expose separate counters:

- `fitness_calls`: objective evaluations performed by the GA engine.
- `local_swap_probes`: neighboring assignments examined by local search.
- `local_search_budget`: maximum probes per child, not per generation or run.

The GA's `--trials` evaluation budget does not include local swap probes.
Printing, visualization, and solution verification can also rescore candidates;
these counters are search accounting, not a measurement of every CPU operation.
For performance comparisons, record elapsed time as well as both work counts.
Use several seeds and compare success rate, best/median cost, and evaluations
to the target. Do not conclude that hybrid search is cheaper merely because it
uses fewer engine evaluations.

## Visual Inspection

Load either exported JSON in `viewer.html`. Facilities retain their colors as
they move between locations. Thicker connections carry more flow, and redder
connections have higher current transport cost. The display shows every pair
with nonzero flow, combining both directions. Inexpensive connections are
drawn first so costly connections remain visible on top; none are filtered out.

Generated instances and the small test instance use their actual grid
coordinates in the viewer, with the proven optimum and percentage gap beside
the current cost. Loaded matrix files without coordinates use a schematic
circle: screen distances then do not represent actual matrix distances. The
total objective includes every pair and diagonal, even when an interaction is
not drawn. For more than 60 facilities the viewer shows assignments as text
instead of a crowded network. The matrices and coordinates are written once per
report (`result.qap_instance`); each frame holds only the assignment and its
cost, so the default 36-facility run writes about 0.8 MB.

Reports open on the final snapshot. Move the generation slider to zero to
inspect the initial random population, then scrub forward to see convergence.
The settings panel and terminal output distinguish reaching a target from
exhausting the evaluation budget.

## Exercises

1. Compare plain and hybrid search over five fixed seeds.
2. Find a seed where swap search reaches a local optimum above the reference.
3. Increase the probe budget: does success improve enough to justify the work?
4. Disable crossover and compare with mutation plus local search.
5. Load a published instance and distinguish its best-known value from a proven
   optimum or a lower bound.

Run the checks from the repository root:

```sh
make test
make -C examples course-check
```
