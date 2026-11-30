# Examples Index

This folder contains the runnable `GA` demo program, the example problem
implementations, and an instructional course for learning genetic algorithms
through the examples in this repo.

## Start Here: Self-Study Course

If you are new to genetic algorithms, start with:

- [course.md](course.md):
  **Genetic Algorithms for the Classical Engineer**. A guided self-study course
  built around the actual `GAK` examples, from first principles through
  constrained operators.

## Teaching Material

- [lesson_plan.md](lesson_plan.md):
  module-by-module teaching sequence with commands and checkpoints
- [prerequisites.md](prerequisites.md):
  what a learner should understand before each stage
- [glossary.md](glossary.md):
  key GA terms mapped to plain-language intuition
- [lab_knapsack.md](lab_knapsack.md):
  guided first lab on binary decision vectors and penalties
- [lab_packing.md](lab_packing.md):
  2D packing with random keys, a feasible-layout decoder, and visual sheets
- [lab_qap.md](lab_qap.md):
  quadratic assignment, permutation operators, exact reference checks, and hybrid search
- [lab_symbolic.md](lab_symbolic.md):
  guided lab on symbolic genes and exact-solution problems
- [lab_numeric.md](lab_numeric.md):
  guided lab on numeric black-box optimization and experiment design
- [lab_constraints.md](lab_constraints.md):
  guided lab on graded constraint scoring
- [lab_sudoku.md](lab_sudoku.md):
  guided comparison between generic and constraint-aware operators
- [lab_first_problem.md](lab_first_problem.md):
  guided design lab for building your first `PopulationProblem`
- [visual_walkthroughs.md](visual_walkthroughs.md):
  quick conceptual map of the example categories
- [experiments.md](experiments.md):
  how to export runs and compare multiple seeds/settings
- [viewer.html](viewer.html):
  local browser viewer for JSON generation reports

## Demo Modes

Run the example driver from this directory:

```sh
./GA <mode>
```

Supported modes:

- `D`: Dome benchmark minimization
- `6`: F6 benchmark minimization
- `A`: alphabet ordering
- `S`: spelling a target word
- `T`: traveling salesman
- `Q`: N-Queens
- `K`: knapsack
- `B`: 2D bin packing / guillotine cutting stock
- `P`: quadratic assignment, with optional local swap improvement
- `L`: Latin square
- `G`: graph coloring
- `M`: timetable scheduling
- `U`: generic Sudoku
- `C`: constraint-aware Sudoku
- `R`: symbolic regression on a CSV (`./GA R --data data/pendulum.csv`; see [../docs/SYMBOLIC_REGRESSION.md](../docs/SYMBOLIC_REGRESSION.md))

## Suggested Learning Order

1. `K` for binary decision vectors
2. `A` and `S` for symbolic chromosomes
3. `D` and `6` (F6) for numeric black-box optimization
4. `Q`, `L`, and `G` for constraint scoring on boards and graphs
5. `M` for scheduling-style symbolic search
6. `U` and `C` for representation and operator design
7. your own first `PopulationProblem`

## Build And Test

Build the examples:

```sh
make -C examples
```

Run the example-target tests:

```sh
make example-tests
```

Run the course/lab smoke checks:

```sh
./check_labs.sh
```

Run a quick multi-seed experiment sweep:

```sh
./sweep_runs.sh K /tmp/gak-knapsack 1 2 3
```

For more tuning guidance, see
[docs/RUNNING_DEMOS.md](../docs/RUNNING_DEMOS.md).
