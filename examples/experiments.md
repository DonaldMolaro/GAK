# Running Experiments

The `GA` runner now supports machine-readable output, and this folder includes
a small sweep tool for comparing multiple seeds.

## Single Run Exports

You can export one run as JSON and per-generation CSV:

```sh
cd examples   # from the repository root
./GA K --seed 1 \
  --report-json /tmp/gak-knapsack.json \
  --report-csv /tmp/gak-knapsack.csv
```

What you get:

- JSON with settings, final summary, and generation reports
- CSV with one row per generation:
  - `generation`
  - `evaluations`
  - `best_fitness`
  - `worst_fitness`

For reports that include visualization payloads, you can also open:

```sh
open viewer.html
```

Then load the generated JSON file into the viewer (or open `viewer.html` in
your browser on Linux). Custom views include:

- traveling salesman route snapshots
- generic and constraint-aware Sudoku boards
- N-Queens, Latin squares, graph coloring, timetables, and knapsack
- 2D packing sheets with stable part colors and hatched unused material
- quadratic assignment with facility locations and costly flow connections
- symbolic regression fits and diagnostics

For packing, for example:

```sh
./GA B --seed 1 --samples 4 --report-json /tmp/gak-packing.json
```

Problems without a custom renderer fall back to a generic gene viewer.

## Multi-Seed Sweeps

For QAP, compare plain and hybrid runs with the same seed list:

```sh
./sweep_runs.sh P /tmp/qap-plain 1 2 3 4 5 -- --facilities 36 --instance-seed 42
./sweep_runs.sh P /tmp/qap-hybrid 1 2 3 4 5 -- --facilities 36 --instance-seed 42 --local-search 50
```

The per-run JSON records additional computation in `result.qap_search`:
`fitness_calls`, `local_swap_probes`, and `local_search_budget`. The sweep's
standard summary does not include these extra fields. Compare them as well as
fitness: a swap probe costs O(n), whereas a full fitness call costs O(n^2).
Equal evaluation budgets do not give plain and hybrid runs equal total work.
Generated reports also record the instance seed and proven optimum. Keep the
instance seed fixed when comparing search settings, and inspect the remaining
gap as well as whether a run reached the optimum. The viewer opens on the final
snapshot; move its slider back to generation zero to watch the improvements.

Use the sweep helper:

```sh
cd examples   # from the repository root
./sweep_runs.sh K /tmp/gak-knapsack 1 2 3
```

You can also forward normal `GA` options after `--`:

```sh
./sweep_runs.sh C /tmp/gak-sudoku 1 2 3 -- --population 64 --trials 500
```

For each seed, the tool writes:

- `run_<seed>.txt`
- `run_<seed>.json`
- `run_<seed>.csv`

It also writes:

- `summary.csv`

The summary contains one row per seed with:

- `generations_completed`
- `evaluations`
- `solution_found`
- `stopped_early`
- `best_fitness` (the best value for the run's direction, so the smallest when
  minimizing)
- `worst_fitness`

## Suggested Experiment Patterns

### Stability across seeds

```sh
./sweep_runs.sh K /tmp/gak-knapsack 1 2 3 4 5
```

Use this to see how noisy a problem is under the same settings.

### Population-size comparison

```sh
./sweep_runs.sh Q /tmp/gak-q-small 1 2 3 -- --population 32
./sweep_runs.sh Q /tmp/gak-q-large 1 2 3 -- --population 128
```

Compare the resulting `summary.csv` files.

### Mutation-rate comparison

```sh
./sweep_runs.sh S /tmp/gak-s-lowmut 1 2 3 -- --mutation 0.005
./sweep_runs.sh S /tmp/gak-s-highmut 1 2 3 -- --mutation 0.02
```

### Generic vs constraint-aware problem design

```sh
./sweep_runs.sh U /tmp/gak-u 1 2 3 -- --trials 500
./sweep_runs.sh C /tmp/gak-c 1 2 3 -- --trials 500
```

This is especially useful for teaching why operator design matters.

## What To Look For

- how much best fitness varies by seed
- whether exact-solution problems stop early consistently
- whether a settings change improves both average and worst-case behavior
- whether a representation/operator change matters more than tuning

## Good Next Step

Once you have a few sweep directories, pull the `summary.csv` files into a
spreadsheet or notebook and compare:

- fitness by seed
- evaluations to solution
- settings vs outcome
