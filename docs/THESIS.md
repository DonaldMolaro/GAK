# Reproducible Evolutionary Search Through a Small Problem Interface

## The Design and Evaluation of GAK, a Genetic Algorithm Framework in C++14

Don Molaro

December 2026

---

## Abstract

Genetic algorithm (GA) software tends to sit at one of two extremes: small
programs written to test one idea, which are hard to reuse, and large
frameworks, which are hard to read and whose results are hard to reproduce
exactly. This paper argues that a third design is practical: a small engine
with a narrow problem interface, in which a problem supplies a fitness
function and may override initialization, crossover and mutation, can serve
as a teaching tool and as a credible research instrument at the same time.

The argument is tested on GAK, a 2,100-line C++14 engine with fourteen
example problems and a symbolic regression application. Four research
questions are examined. First, seeded runs are bit-for-bit identical across
GCC with libstdc++ and Clang with libc++ in all 55 runs tested, because every
random draw goes through portable helpers rather than the standard library's
implementation-defined distributions. Second, a 10-seed sweep of fourteen
problems shows where generic operators suffice (six of fourteen reach their
optimum on every seed with the default bit or symbol operators) and where a
representation change is needed: permutation operators for routing and
assignment, a random-key decoder for packing, and row-preserving operators
for Sudoku. Third, the same interface hosts a complete symbolic regression
method, with stack-based postfix programs, per-term least-squares
coefficients, deterministic constant tuning, restarts and cross-validated
model selection. It recovers the true structure in 57 of 70 runs on one- and
two-input datasets and 29 of 50 runs on three- to ten-input datasets, all
with noise at about 30% of the signal's spread. Fourth, performance work
under a strict "results must not change" rule cut run times by 7 to 16 times
on the slowest problems while every seeded output stayed byte-identical to
the previous release.

The paper concludes that exact reproducibility is cheap to obtain if it is
designed in from the start, that representation matters more than parameter
tuning for constrained problems, and that a narrow interface does not
prevent serious applications.

---

## 1. Introduction

### 1.1 Motivation

Genetic algorithms search by keeping a population of candidate solutions,
selecting the better ones, and recombining and perturbing them to make the
next generation (Holland, 1975; Goldberg, 1989). The idea is simple enough
to explain in an afternoon, yet GA software is rarely simple. Research
prototypes often hard-code one problem, one encoding and one set of
operators. General frameworks such as ECJ (Luke, 2017), DEAP (Fortin et al.,
2012) and ParadisEO (Cahon, Melab and Talbi, 2004) are powerful, but they ask
a newcomer to learn a large configuration and class system before running a
first experiment.

Two practical problems follow. The first is **readability**: a student or
engineer who wants to know exactly what a run did must trace a great deal of
code. The second is **reproducibility**: a GA is a stochastic search, and its
result for a given seed depends on every random draw. The C++ standard fixes
the output of `std::mt19937` (Matsumoto and Nishimura, 1998), but it leaves
the algorithms behind `std::uniform_int_distribution`,
`std::uniform_real_distribution`, `std::bernoulli_distribution` and
`std::shuffle` to the implementation (ISO/IEC 14882:2014). The same seed
therefore gives different runs under libstdc++ (the usual library on Linux)
and libc++ (the usual library on macOS). A result published from one machine
cannot be checked bit for bit on another.

### 1.2 Thesis

This paper argues that a GA framework can be small, exactly reproducible and
still capable of serious work, provided that three design decisions are made
early:

1. the engine owns the search loop, and a problem owns only its meaning,
   through a narrow interface of a few overridable hooks;
2. every random draw goes through portable helpers that consume raw
   generator output, and every floating-point operation that affects a
   decision is made deterministic;
3. the problem decides its own representation and may replace the generic
   operators when the generic ones would break its constraints.

### 1.3 Research questions

The thesis is examined through four questions.

- **RQ1 (reproducibility).** Can a GA engine guarantee bit-identical seeded
  runs across compilers and standard libraries, and what does the guarantee
  require?
- **RQ2 (representation).** On which problem classes do generic bit and
  symbol operators suffice, and when does a problem need its own encoding,
  decoder or operators?
- **RQ3 (capability).** Can a narrow problem interface host a complete,
  methodologically careful application, and how well does that application
  perform?
- **RQ4 (performance).** Can a framework built for reproducibility be made
  fast without changing a single result?

### 1.4 Contributions

- A design for exact cross-library reproducibility of stochastic search, and
  its verification on all modes and datasets of the framework (Section 5).
- A 10-seed empirical survey of fourteen problems that separates
  representation-limited problems from budget-limited ones (Section 6).
- A symbolic regression method built entirely on the problem interface,
  with an evaluation that measures structure recovery against the noise-free
  truth, and ablations of its main components (Section 7).
- A set of performance techniques that preserve bit-identical results,
  including incremental re-evaluation during constant tuning, and a negative
  result: a numerically "better" least-squares ridge that halved structure
  recovery (Section 8).

### 1.5 Outline

Section 2 reviews the background. Section 3 describes the framework and
Section 4 the experimental method. Sections 5 to 8 answer the four research
questions in turn. Section 9 discusses the findings and the threats to their
validity, Section 10 lists limitations and future work, and Section 11
concludes. Appendix A gives the commands that reproduce every number in the
paper.

---

## 2. Background and Related Work

### 2.1 Genetic algorithms

The canonical GA encodes a candidate as a fixed-length string, selects
parents with probability related to fitness, applies crossover and mutation,
and replaces the population (Holland, 1975; Goldberg, 1989). Many variations
matter in practice. **Rank-based selection** assigns selection weights by
rank rather than raw fitness, which keeps selection pressure stable as
fitness values converge (Baker, 1985; Whitley, 1989). **Tournament
selection** picks the best of a few random members (Goldberg and Deb, 1991).
**Steady-state replacement**, which replaces only part of the population
each generation, keeps good members and is the approach of GENITOR (Whitley,
1989). The No Free Lunch theorems (Wolpert and Macready, 1997) show that no
search method beats all others over all problems, which makes the match
between representation and problem the central design question.

### 2.2 Representation and constraint handling

Generic operators can destroy problem structure. Swapping a gene in a
permutation creates a duplicate and drops an element. Three families of
remedy are common. **Specialized operators** preserve structure by
construction, such as order crossover for permutations (Davis, 1985).
**Decoders** map an unconstrained genome to a legal solution; random keys,
where sorting real-valued genes yields a permutation, are a classic example
(Bean, 1994). **Repair and penalty** methods let operators break constraints
and then fix or penalize the result. Puzzle problems such as Sudoku have
been attacked with GAs that keep rows or blocks legal (Mantere and Koljonen,
2007).

### 2.3 Hybrid search

Combining a GA with local search, often called a memetic algorithm
(Moscato, 1989), is standard for problems such as the quadratic assignment
problem (QAP), where swap-based local search is strong (Taillard, 1991). A
hybrid can write the improved solution back into the genome (Lamarckian) or
use it only to score the genome (Baldwinian). Hinton and Nowlan (1987)
showed that the Baldwinian form can guide evolution, and Whitley, Gordon and
Mathias (1994) compared the two on function optimization.

### 2.4 Symbolic regression

Symbolic regression searches the space of formulas, not only their
coefficients. Genetic programming made it popular (Koza, 1992). Schmidt and
Lipson (2009) showed that it can recover physical laws from data, and La
Cava et al. (2021) benchmarked many modern methods. Three ideas from this
literature are used here. **Stack-based or linear programs** encode formulas
as instruction strings rather than trees, so that string operators apply
(Perkis, 1994). **Linear scaling** fits an intercept and slope to each
candidate by least squares, so that the search only has to find the shape of
a formula (Keijzer, 2003). **Parsimony pressure** penalizes formula size to
limit bloat (Luke and Panait, 2006). For model selection, the
one-standard-error rule picks the simplest model whose cross-validated error
is within one standard error of the best (Breiman et al., 1984; Hastie,
Tibshirani and Friedman, 2009). Friedman's first benchmark function, with
ten inputs of which five are irrelevant, is a standard test (Friedman,
1991).

### 2.5 Combinatorial benchmarks

The QAP assigns facilities to locations to minimize the sum of flow times
distance (Koopmans and Beckmann, 1957), and QAPLIB (Burkard, Karisch and
Rendl, 1997) defines the file format used here. Two-dimensional bin packing
and guillotine cutting stock pack rectangles onto stock sheets, with cuts
running edge to edge (Gilmore and Gomory, 1965; Lodi, Martello and Monaci,
2002). Schaffer's F6 function, with concentric rings of local optima around
its global minimum, is a classic GA test (Schaffer et al., 1989).

### 2.6 Positioning

GAK is closest in spirit to small C++ libraries such as GAlib (Wall, 1996),
but differs in three ways that this paper tests: exact cross-library
reproducibility as a design requirement, a problem interface through which a
problem can replace any operator, and an evaluation methodology that
separates what a GA cannot represent from what it has not yet found.

---

## 3. The GAK Framework

### 3.1 Engine and problem interface

The engine, in `src/`, is 2,101 lines of C++14 with no dependencies beyond
the standard library. A `Population` holds candidates (`Chromosome` objects
over a `BaseString` of genes) and runs the search loop. A problem is a class
derived from `PopulationProblem`, and the engine never needs to know what the
genes mean. The interface has two required hooks and seven optional ones:

| Hook | Purpose | Default |
|---|---|---|
| `evaluateFitness` | Score a genome | required |
| `printCandidate` | Show a genome as text | required |
| `validatePopulation` | Reject incompatible settings before a run | accept |
| `hasReachedSolution` | Report an exact solution, ending the run early | never |
| `initializeCandidate` | Create a random genome | uniform random genes |
| `mateCandidates` | Crossover | single-point (fixed or variable length) |
| `mutateCandidate` | Mutation | per-gene replacement |
| `writeVisualizationJson`, `writeSampleJson` | Frames for the browser viewer | none |
| `summarizePopulation` | A per-generation population statistic | none |

Overriding the three operator hooks is how a problem changes its
representation without touching the engine.

### 3.2 Representation

A `BaseString` holds a fixed or variable number of genes, each taking one of
`baseStates` values. Two states give a classic bit string; more give a
symbolic string. Genes are stored as whole integers. A bit view is derived
on demand, for problems that decode binary numbers. Chromosomes are limited
to 2,048 genes.

### 3.3 Search loop

Each generation selects parents, breeds children until the replacement
quota is filled, and replaces the worst members. The settings are
enumerations, each validated before a run starts:

- **Operation:** minimize or maximize.
- **Selection:** roulette wheel, uniform random, or tournament of a given
  size.
- **Fitness transform for roulette selection:** raw evaluation; windowed
  (relative to the worst member); or linear-normalized, which is rank-based.
- **Replacement:** all members, all but the best, half, a quarter, or the
  two worst. Every mode except "all" keeps the best member (elitism).
- **Duplicates:** allowed, or rejected at insertion. With rejection, up to
  50 mating attempts are made per open slot.
- **Length:** fixed or variable.

A run ends when the evaluation budget is spent, when the problem reports an
exact solution, or after 50 consecutive generations in which no child was
accepted (a stalled run).

### 3.4 Reproducibility design

Every random draw in the engine and the example problems goes through four
helpers in `src/random.hh`: `uniformInt`, `uniformUnit`, `chance` and
`shuffle`. They consume only raw `std::mt19937` output. Integers use
rejection sampling. Real numbers use 53 bits from two 32-bit draws.
`shuffle` is a fixed Fisher–Yates loop. The population is sorted with a
stable sort, so ties keep their order. The build passes `-ffp-contract=off`,
which stops the compiler fusing `a*b + c` into one rounding step, because
GCC and Clang fuse differently. Restart seeds are derived from the base seed
by a fixed formula, so restart 1 of a multi-restart run reproduces a plain
run.

### 3.5 Reports and the viewer

A run can write a JSON report with one frame per generation. Each frame
records the best candidate, fitness at five quantiles of the population, an
optional set of members sampled at evenly spaced fitness ranks, and an
optional problem-specific summary. A single HTML page, `viewer.html`, plays
the frames back. It draws problem-specific views: paths, boards, packings,
assignment networks, and for regression the fitted curve, residuals,
partial-dependence effects and term timelines. The report records the seed
and settings, so any frame can be regenerated.

### 3.6 The example problems

Fourteen problems ship with the framework and run through one command-line
program. They cover four kinds of representation:

| Mode | Problem | Genome | Operators |
|---|---|---|---|
| `D` | Dome function | 32 bits | generic |
| `6` | Schaffer F6 | 44 bits | generic |
| `A` | Alphabet ordering | 26 symbols | generic |
| `S` | Spell a word | variable-length symbols | generic, variable length |
| `T` | Traveling salesman (26 cities, open path) | permutation | order crossover, swap mutation |
| `Q` | 8 queens | 8 symbols | generic |
| `K` | Knapsack (12 items) | 12 bits | generic |
| `L` | 5×5 Latin square | 25 symbols | generic |
| `G` | Graph coloring (16 nodes, 3 colors) | 16 symbols | generic |
| `M` | Timetable (8 events) | 8 symbols | generic |
| `U` | Sudoku | 81 symbols | generic |
| `C` | Sudoku | 81 symbols | row-preserving crossover and swap mutation, locked givens |
| `B` | 2D bin packing (22 parts) | random keys | generic, with a guillotine decoder |
| `P` | Quadratic assignment (36 facilities) | permutation | order crossover, swap mutation, optional local search |
| `R` | Symbolic regression | variable-length postfix program | generic crossover with length cap |

---

## 4. Method

### 4.1 Platform

All measurements were made on one 4-core aarch64 machine running Fedora 42,
with GCC 15.2.1 (libstdc++) and Clang 20.1.8 (libc++). Builds used `-O2` and
`-ffp-contract=off`. Times are wall-clock times; where a run was repeated,
the best time is reported.

### 4.2 Seeds and budgets

Every problem ran with its built-in default settings and seeds 1 to 10. No
parameter was tuned per seed. Ten seeds is a small sample, so the results
are reported as counts and ranges rather than as significance tests, and
differences of one or two runs in ten are not treated as meaningful.

### 4.3 Measures

- **Solved:** the problem's own `hasReachedSolution` hook fired. Where a
  problem has no hook but its optimum is known (knapsack, by enumerating all
  4,096 subsets), the best fitness is compared with the optimum.
- **Best fitness:** the best member at the end of the run.
- **Evaluations:** fitness calls, the budget unit. Local-search probes in
  QAP are counted separately, because they are not fitness calls.
- **For regression, structure recovered:** the fitted formula's error
  against the noise-free true curve, in units of the noise, is within 0.15
  of the error of the true formula fitted to the same noisy training rows
  (the "oracle"). Test R² on held-out rows is reported as well, since that
  is what can be measured on real data.

### 4.4 Reproducibility test

For RQ1, the same source was built with both toolchains. The text output of
every problem mode at seeds 1, 2 and 3 and of symbolic regression on all
thirteen datasets was compared by checksum, and a JSON report was compared
byte for byte.

---

## 5. RQ1: Exact Reproducibility

### 5.1 Result

All 55 runs (fourteen modes at three seeds each, plus thirteen regression
datasets) produced byte-identical output under GCC with libstdc++ and Clang
with libc++. The JSON report compared was identical as well. The
multithreaded regression runner (Section 8) also gives identical output for
any thread count. ThreadSanitizer reported no data races.

### 5.2 What the guarantee required

The guarantee came from four separate fixes, each of which alone breaks
reproducibility.

1. **Distributions.** Replacing every `<random>` distribution and
   `std::shuffle` with the portable helpers. This was the largest change. It
   touched the engine and every example problem.
2. **Sorting.** Making the population sort stable. With an unstable sort,
   members of equal fitness can come out in a different order on another
   library, which changes which members are replaced.
3. **Floating-point contraction.** Building with `-ffp-contract=off`. Without
   it, GCC and Clang fuse different multiply-adds, so fitness values differ
   in the last bit. The search then branches differently when two candidates
   are compared.
4. **Order of summation.** Keeping every floating-point sum in a fixed order.
   This is a constraint on future changes as much as a fix (Section 8).

### 5.3 What the guarantee does not cover

Math-library functions such as `sin`, `exp` and `log` are not required to
be correctly rounded, and their last bit can differ between operating
systems' math libraries. Both toolchains here used the same system math
library, so the test covers compilers and C++ standard libraries, not math
libraries. Builds with `-ffast-math`, or problem code that draws from
`<random>` distributions directly, are also outside the guarantee.

### 5.4 Answer to RQ1

Yes. Exact reproducibility across compilers and standard libraries is
achievable, and it costs little once it is designed in. It is very hard to
add later, because every random draw and every floating-point decision in
the code must be found and changed.

---

## 6. RQ2: When Generic Operators Suffice

### 6.1 Results

Table 1 gives the 10-seed sweep. "Solved" counts runs in which the problem's
solution hook fired.

**Table 1.** Ten seeds per problem, default settings.

| Mode | Problem | Solved | Best fitness (range over seeds) | Reference | Median evaluations |
|---|---|---|---|---|---|
| `D` | Dome | 10/10 | 100 | optimum 100 | 1,814 |
| `Q` | 8 queens | 10/10 | 28 | 28 non-attacking pairs | 2,449 |
| `L` | Latin square | 10/10 | 50 | 50 | 5,624 |
| `G` | Graph coloring | 10/10 | 29 | 29 | 1,574 |
| `M` | Timetable | 10/10 | 108 | 108 | 1,100 |
| `K` | Knapsack | (no hook) | 60 on every seed | optimum 60 | 12,018 (budget) |
| `S` | Spell | 8/10 | 6–7 | 7 letters | 3,763 |
| `B` | Bin packing | 10/10 | 3 sheets | lower bound 3 | 1,200 |
| `6` | Schaffer F6 | 0/10 | 1.00–79.2 | 1.0 at the origin | 5,009 (budget) |
| `A` | Alphabet | 0/10 | 644–648 | 650 | 160,091 (budget) |
| `T` | Salesman | (no hook) | 1,811–2,086 | unknown | 200,073 (budget) |
| `U` | Sudoku, generic | 0/10 | 471–478 | 513 | 20,086 (budget) |
| `C` | Sudoku, row-preserving | 0/10 | 496–504 | 513 | 12,114 (budget) |
| `P` | QAP, 36 facilities | 0/10 | 2,702–3,500 | optimum 1,926 | 100,000 (budget) |

The rows fall into three groups.

**Generic operators suffice.** Dome, 8 queens, the Latin square, graph
coloring, the timetable and the knapsack are solved on every seed with the
default bit or symbol operators, mostly within a few thousand evaluations.
These problems share a property: any gene can take any value without making
the genome meaningless, and fitness rewards partial progress gradually.
Spelling, with variable-length genomes, reaches the full word on 8 of 10
seeds.

**Generic operators reach the neighbourhood but not the solution.** F6 shows
the classic trap. Three of ten runs reached the global basin (fitness within
0.00001 of 1.0), six stopped on the first ring of local optima (10.72), and
one stopped on an outer ring (79.2). The alphabet problem, which asks the
genes to form a sorted permutation, comes within two to six points of
perfect on every seed but never reaches it. Generic mutation must change one
letter into another, which almost always duplicates a letter, so the last
few out-of-order pairs cannot be fixed one gene at a time.

**The representation is the limit.** On Sudoku, the generic version ends at
471 to 478 of 513, and the row-preserving version, whose operators keep every
row a permutation and never move a given, ends at 496 to 504. The
constraint-aware operators close about two thirds of the remaining gap
(medians 473 and 499) while using fewer evaluations (12,114 against 20,086).
Neither solves the puzzle. Since its operators can only ever produce
permutation rows, the remaining errors lie in columns and boxes, and they
need moves that coordinate several rows at once.

### 6.2 Decoders and specialized operators

Three problems use the interface to change representation.

**The salesman and QAP** override all three operator hooks: a random
permutation at initialization, order crossover (Davis, 1985) and swap
mutation. No illegal tour or assignment is ever created, so no repair or
penalty is needed.

**Bin packing** keeps the engine's generic operators and moves the structure
into a decoder (Bean, 1994). Each part has a priority gene and a rotation
gene. Sorting the priorities gives a placement order, and a first-fit
guillotine decoder places the parts. Every genome decodes to a legal
packing, so crossover and mutation cannot lose or duplicate a part. The
built-in instance was made by cutting three 20×20 sheets into 22 pieces and
removing two small ones, so three sheets are achievable at 95% fill. Table 2
shows that the GA is doing real work:

**Table 2.** Bin packing, seeds 1–10.

| Settings | Bound reached in generation 0 | Bound reached | Median generations |
|---|---|---|---|
| defaults (population 100, 12,000 evaluations) | 0/10 | 10/10 | 22 |
| population 24, 1,200 evaluations, mutation 0.01 | 0/10 | 3/10 | (budget) |
| population 24, 1,200 evaluations, mutation 0.10 | 0/10 | 4/10 | (budget) |
| defaults, rotation disabled | 4/10 | 10/10 | 2 |

The last row is counter-intuitive: disabling rotation makes this instance
easier. The pieces were cut unrotated, so a perfect layout exists without
rotation, and the rotation genes only enlarge the search space. An earlier
12-part instance was solved in generation 0 on every seed. It measured
nothing about the GA, which is why it was replaced.

### 6.3 The cost of a hybrid

QAP shows how a budget measured in fitness calls can mislead. With the
plain GA, the 36-facility runs ended 40% to 82% above the proven optimum
(median 57%). Adding swap-based local search with 50 probes per child
lowered the median gap to 45% (range 20% to 68%) for the same 100,000 fitness
calls. Those runs also made about 5 million local-search probes. A probe
computes a swap's cost change in O(n), about 1/36 of a full O(n²)
evaluation at n = 36, so the probes amount to about 140,000 extra
evaluation-equivalents. The hybrid used more than twice the computation. The
framework reports probes separately from fitness calls for this reason.

The optimum is known because the generated instance places every nonzero
flow between grid neighbours, at distance 1. No assignment can do better
than distance 1 per flow, and the generating assignment achieves it, so the
lower bound is attained.

### 6.4 Answer to RQ2

Generic operators suffice when any value of any gene leaves the genome
meaningful and fitness rewards partial progress. When the solution must be a
permutation, or must satisfy constraints across genes, the representation
sets the ceiling, and parameter tuning cannot lift it. The interface made
each change of representation local to one problem class: operators for
permutations and Sudoku, a decoder for packing. The engine never changed.

---

## 7. RQ3: Symbolic Regression Through the Problem Interface

### 7.1 Method

Symbolic regression is the most demanding application in GAK. It is built
entirely on the problem interface, with no changes to the engine.

**Encoding.** A genome is a variable-length string of instructions, run by a
stack machine (Perkis, 1994). Instructions push an input (each input appears
three times in the alphabet, so constants do not dominate), push a constant
(`0.1, 0.5, 1, 2, 3, 5, 10`), apply a unary operator (`sin, cos, exp, log,
sqrt, square, negate`), or combine the top two values (`+ − × ÷`). An
instruction that would underflow the stack is skipped, and only instructions
that feed the final value form the formula. Every gene string is therefore a
valid formula, and the engine's variable-length crossover and point
mutation apply unchanged. Two hooks are overridden, and neither changes what
the operators do: initialization draws programs of a bounded starting
length, and crossover caps children at 64 genes.

**Per-term coefficients.** The formula is split at its top-level `+` and `−`
into additive terms. The model `y ≈ a + Σ bᵢ·termᵢ` is then fitted by least
squares, with up to eight terms. With one term this is linear scaling
(Keijzer, 2003). The GA only has to find the terms; their weights are fitted
for it.

**Fitness.** `MSE / var(y) + 0.002 · (nodes + 6·(terms − 1))`. The first
part is 0 for a perfect fit and 1 for predicting the mean. The second is a
parsimony penalty in which each extra term costs six nodes, because its
fitted coefficient can follow noise just as extra nodes can.

**Constant tuning.** The constant table cannot express a value such as the
0.3 in `exp(−0.3t)`. Before scoring, each formula's constants are refined by
a deterministic pattern search of up to 40 evaluations. The tuned values are
used for fitness, but the genes keep their table values, a Baldwinian scheme
(Hinton and Nowlan, 1987).

**Restarts.** Four independent populations of 400 run with derived seeds,
and the one with the lowest training fitness is reported. The budget is
15,000 evaluations per restart for each pair of inputs.

**Model selection.** Training error always rewards terms that fit noise. So
the best formula of each size is archived across all restarts, each archived
structure is scored by 5-fold cross-validation on the training rows, and
the smallest within one standard error of the best is chosen (Breiman et
al., 1984). Held-out test rows play no part, so the reported test score is
an honest estimate.

### 7.2 Datasets

Thirteen CSV files ship with the framework, each generated from a known
formula with noise at about 30% of the signal's spread. They include a line,
a quadratic, a sine with a trend, an exponential decay, a pendulum period
(`2π√(L/g)`), a rational function, a two-input interaction, Newton's
gravitation, the ideal gas law, mechanical energy, a five-input polynomial,
Friedman's first function (Friedman, 1991), and a line with gross outliers.
The outlier file is excluded from the counts, since squared error is
expected to fail on it.

### 7.3 Results

**Table 3.** One or two inputs, seeds 11–20.

| Dataset | Structure recovered | Median test R² |
|---|---|---|
| line | 7/10 | 0.960 |
| quadratic | 9/10 | 0.863 |
| sine with trend | 10/10 | 0.902 |
| exponential decay | 10/10 | 0.788 |
| pendulum | 5/10 | 0.933 |
| rational | 8/10 | 0.882 |
| two-input interaction | 8/10 | 0.906 |
| **Total** | **57/70** | |

**Table 4.** Three to ten inputs, seeds 11–20.

| Dataset | Inputs | Structure recovered | Median test R² (true formula) |
|---|---|---|---|
| gravitation | 3 | 0/10 | 0.977 (0.986) |
| ideal gas | 3 | 10/10 | 0.983 (0.991) |
| mechanical energy | 3 | 10/10 | 0.992 (0.990) |
| five inputs | 5 | 5/10 | 0.865 (0.907) |
| Friedman #1 | 10 | 4/10 | 0.967 (0.964) |
| **Total** | | **29/50** | |

On Friedman #1 the search typically finds `9.9·sin(3.13·x1·x2)`,
rediscovering π inside the sine, along with `9.9·x4` and `4.7·x5`. It
approximates `20(x3 − 0.5)²` and ignores the five irrelevant inputs. Its
median test R² equals the true formula's. Over a wider range of seeds (11 to
70), Friedman #1 recovered the structure on 20 of 60.

### 7.4 Ablations

Each component was measured by removing or changing it, with everything else
held fixed (Table 5). The ablations were run during development, on a build
in which the full method scored 58 of 70 and 31 of 50. The current counts
(57 and 29) differ by one and two runs, within the seed-to-seed variation of
Section 4.2.

**Table 5.** Effect of the main components, measured during development.

| Change | One/two inputs (of 70) | Three to ten inputs (of 50) |
|---|---|---|
| Full method (at the time) | 58 | 31 |
| One shared coefficient instead of one per term | 49 | 20 (Friedman #1: 0/10)¹ |
| No extra-term penalty | 52 (line: 1/10) | — |
| Fewer copies of each input in the alphabet¹ | — | 19–23 |

¹ Measured with one shared coefficient and the smaller one- and two-input
budget, so the baseline for this row is 20, not 31.

Model-selection rules were compared earlier in development, before per-term
coefficients were added (Table 6). Choosing the lowest cross-validated error
is worse than no selection at all. Picking the best of 20 or more formulas
by a noisy estimate overfits the estimate, which is why the
one-standard-error rule is needed.

**Table 6.** Model selection rules, one- and two-input datasets, before
per-term coefficients.

| Rule | Structure recovered (of 70) |
|---|---|
| None (the GA's best training formula) | 53 |
| 5-fold CV, lowest error | 42 |
| 5-fold CV, within 0.5 standard errors | 54 |
| 5-fold CV, within 1 standard error (adopted) | 49 |
| 10-fold CV, within 0.5 / 1 standard error | 52 / 49 |

The adopted rule recovered fewer structures than the 0.5 rule here, but it
never lowered a median test score. It also removed the noise-fitting
wiggles that most runs otherwise attach to the line. The choice trades a
little structure recovery for robustness against overfitting.

### 7.5 Failures

Two failures show what the measures can and cannot tell apart.

- **Pendulum.** Over lengths of 0.1 to 3 m, with 30% noise, a straight line
  in L predicts the held-out rows as well as √L does, and in fact slightly
  better. The one-standard-error rule picks the simpler line. It is the
  better predictor, but not the true law. A looser rule (`--cv-se 0.5`)
  keeps √L on 8 of 10 seeds, at the cost of keeping noise terms on the
  line.
- **Gravitation.** The median curve error (0.78 noise units) sits just above
  the recovery threshold (0.76), and test R² is close to the true formula's
  (0.977 against 0.986). The search finds an accurate approximation of
  `m1·m2/r²`, not the law itself, so the count swings between 0 and 3 of 10
  across seed ranges.

### 7.6 Answer to RQ3

Yes. A complete symbolic regression method ran through the same hooks as the
8-queens problem. The encoding made every genome valid, so it needed no
operator changes beyond a length cap. Its components were justified by
ablation. On heavily noisy data it recovered the true structure in 86 of 120
runs, and its test R² was close to that of the true formula even where it
did not recover the structure.

---

## 8. RQ4: Performance Without Changing Results

### 8.1 The constraint

Section 5 makes a strong promise, and performance work threatens it. Most
standard optimizations, such as vectorized reductions, reordered sums or
fused arithmetic, change floating-point results in the last bit, and in a
search a changed bit changes the path. The rule adopted was strict: an
optimization was accepted only if every seeded output of every mode and
dataset stayed byte-identical to the previous release (v1.0.0), under both
toolchains.

### 8.2 Profile

Profiling showed that run time was not where arithmetic would suggest. In
the traveling salesman, 83% of the time went to reading genes one bit at a
time from packed storage. In symbolic regression, about 95% of the time
went to constant tuning: 40 tuning steps per formula, each re-evaluating the
whole formula and refitting every term. A GPU was ruled out at this stage,
because a formula over 250 rows is a few thousand operations, less than the
cost of launching one GPU kernel, and because GPU transcendental functions
would break reproducibility.

### 8.3 Techniques

1. **Whole-integer gene storage.** Each gene is stored as an integer, and the
   bit view is derived on demand. Reading a gene becomes an array access, and
   comparing two chromosomes a single vector comparison.
2. **No display work during fitness.** The fitness path no longer builds the
   formula text or a held-out score on every evaluation.
3. **Column-major inputs and in-place results.** Inputs are stored one
   column per input, and the fit reads the evaluator's buffer in place
   instead of copying it.
4. **Incremental constant tuning.** A changed constant affects only its own
   node, the nodes above it, and the one additive term containing it. Each
   tuning step recomputes only those. The least-squares sums are kept per
   term, so only the changed term's sums are refitted. A rejected step
   restores a saved copy. Every sum still adds rows in the same order, so the
   result is bit-for-bit the from-scratch result. A unit test asserts this
   equality directly.
5. **Threaded restarts.** Each regression restart gets its own copy of the
   problem and its own population, and runs on its own thread. Afterwards the
   per-size archives are merged in restart order, replacing an entry only on
   a strictly lower error. That gives exactly the archive of running the
   restarts one after another.

### 8.4 Results

**Table 7.** Run times before and after. Seeded output is identical in every
row.

| Run | v1.0.0 | After | Speedup |
|---|---|---|---|
| Alphabet (`A`) | 25.8 s | 1.64 s | 16× |
| Traveling salesman (`T`) | 5.97 s | 0.61 s | 10× |
| Sudoku, generic (`U`) | 0.59 s | 0.05 s | 12× |
| Regression, Friedman #1, 1 thread | 29.7 s | 11.8 s | 2.5× |
| Regression, Friedman #1, 4 threads | 29.7 s | 4.2 s | 7.1× |
| Regression, two inputs, 4 threads | 1.27 s | 0.29 s | 4.4× |

### 8.5 A negative result

During a code audit, the least-squares ridge looked like a bug. The ridge is
a small value added to the diagonal, scaled by the average column, and it
shrinks the coefficient of any term much smaller than the others. A
per-column ridge fixed that, and on a synthetic test with inputs 10⁶ apart in
scale it gave the correct coefficients where the shared ridge did not. It
also halved structure recovery on Friedman #1, from 21 to 11 of 60 seeds
(seeds 11 to 70).
Testing each change on its own isolated the ridge as the cause. The
mechanism was not established. One plausible explanation is that the shared
ridge acts as an implicit prior against explosive terms, such as high powers
or nested exponentials: their large values dominate the average column, so
the ridge shrinks every other term in the same formula and makes such
formulas score worse. The change was reverted, and the
mixed-scale weakness is now documented.

The lesson is that, in a search, numerical correctness of one component and
quality of the search are different properties, and only the second is
measured by the benchmark.

### 8.6 Answer to RQ4

Yes. Large speedups were possible without changing any result, because the
largest costs came from data layout and repeated work, not from the
arithmetic that reproducibility constrains. The rule against changing
results was demanding, but it made every optimization easy to verify: a
checksum comparison against the previous release.

---

## 9. Discussion

### 9.1 What the evidence supports

The four answers support the thesis. Reproducibility across standard
libraries needed only discipline: a few helpers, a stable sort and one
compiler flag. The narrow interface did not limit the problems. Permutation
operators, a packing decoder, constrained Sudoku moves, a QAP hybrid and a
complete regression method were all added without engine changes. And the
reproducibility guarantee, far from blocking optimization, made it
verifiable.

### 9.2 Representation over parameters

The sweep suggests a practical rule. If a problem is solved on every seed by
generic operators, its genes are independent enough for the defaults. If it
is consistently close but never solved, as with the alphabet, F6 and both
Sudokus, the representation or the operators are the limit, and the next
step is a structure-aware operator, not a larger budget. Section 6 showed
this twice. The row-preserving Sudoku operators gained more with fewer
evaluations. And the packing instance became easier, not harder, when part
of the representation (rotation) was removed.

### 9.3 Threats to validity

- **Sample size.** Ten seeds per configuration detects large effects only.
  Several regression counts move by two or three between seed ranges, as
  Section 7.5 shows for gravitation.
- **One machine.** All timings come from one 4-core aarch64 machine, and the
  reproducibility test used one math library.
- **Synthetic data.** The regression datasets were generated by the author
  from known formulas, at one noise level. Real data has correlated inputs,
  heteroscedastic noise and unknown structure. The SRBench suite (La Cava et
  al., 2021) would be a stronger, independent test.
- **Benchmark design by the author.** The built-in packing instance was
  chosen because the earlier one was too easy, so it is not a random sample
  of packing problems. The QAP instances are generated with a known optimum,
  which makes them easier to evaluate than the QAPLIB instances.
- **Unequal work in hybrids.** As Section 6.3 shows, evaluation budgets do
  not equalize the work of hybrid and plain searches.

---

## 10. Limitations and Future Work

The framework's concrete limits are catalogued in `docs/LIMITATIONS.md`. The
most important for future work are:

- **Island populations with migration.** These would address strong local
  optima such as `x1·(x2 + c)` in place of `x1·x2 + sin(x1)`, which restarts
  only partly escape.
- **Robust loss functions** (absolute or Huber error) for data with
  outliers.
- **Input screening** before the search, for regression on hundreds of
  inputs.
- **Fitness caching.** A chromosome that reappears is evaluated again.
- **Parallel evaluation within one population.** Threads currently
  parallelize only independent restarts.
- **Independent benchmarks.** SRBench for regression, and QAPLIB instances
  with published optima for QAP.
- **Decoder variety for packing.** The fixed split rule limits which
  layouts can be produced.

---

## 11. Conclusion

GAK shows that a genetic algorithm framework can be small enough to read,
exact enough to reproduce on another machine, and capable enough to host a
competitive symbolic regression method. Exact reproducibility costs almost
nothing if it is designed in, and very much if it is not. A problem
interface of a few hooks is enough when a problem may replace the operators
that would break its constraints. And holding performance work to an exact
"results must not change" rule turned out to be a help rather than an
obstacle, since it reduced verification to comparing checksums.

---

## References

- Baker, J. E. (1985). Adaptive selection methods for genetic algorithms. In
  *Proceedings of the First International Conference on Genetic Algorithms*,
  101–111.
- Bean, J. C. (1994). Genetic algorithms and random keys for sequencing and
  optimization. *ORSA Journal on Computing*, 6(2), 154–160.
- Breiman, L., Friedman, J. H., Olshen, R. A., and Stone, C. J. (1984).
  *Classification and Regression Trees*. Wadsworth.
- Burkard, R. E., Karisch, S. E., and Rendl, F. (1997). QAPLIB – A quadratic
  assignment problem library. *Journal of Global Optimization*, 10(4),
  391–403.
- Cahon, S., Melab, N., and Talbi, E.-G. (2004). ParadisEO: A framework for
  the reusable design of parallel and distributed metaheuristics. *Journal
  of Heuristics*, 10(3), 357–380.
- Davis, L. (1985). Applying adaptive algorithms to epistatic domains. In
  *Proceedings of the 9th International Joint Conference on Artificial
  Intelligence*, 162–164.
- Fortin, F.-A., De Rainville, F.-M., Gardner, M.-A., Parizeau, M., and
  Gagné, C. (2012). DEAP: Evolutionary algorithms made easy. *Journal of
  Machine Learning Research*, 13, 2171–2175.
- Friedman, J. H. (1991). Multivariate adaptive regression splines. *The
  Annals of Statistics*, 19(1), 1–67.
- Gilmore, P. C., and Gomory, R. E. (1965). Multistage cutting stock
  problems of two and more dimensions. *Operations Research*, 13(1), 94–120.
- Goldberg, D. E. (1989). *Genetic Algorithms in Search, Optimization, and
  Machine Learning*. Addison-Wesley.
- Goldberg, D. E., and Deb, K. (1991). A comparative analysis of selection
  schemes used in genetic algorithms. In *Foundations of Genetic
  Algorithms*, 69–93.
- Hastie, T., Tibshirani, R., and Friedman, J. (2009). *The Elements of
  Statistical Learning* (2nd ed.). Springer.
- Hinton, G. E., and Nowlan, S. J. (1987). How learning can guide evolution.
  *Complex Systems*, 1(3), 495–502.
- Holland, J. H. (1975). *Adaptation in Natural and Artificial Systems*.
  University of Michigan Press.
- ISO/IEC 14882:2014. *Information technology — Programming languages —
  C++*.
- Keijzer, M. (2003). Improving symbolic regression with interval arithmetic
  and linear scaling. In *Genetic Programming: EuroGP 2003*, LNCS 2610,
  70–82.
- Koopmans, T. C., and Beckmann, M. (1957). Assignment problems and the
  location of economic activities. *Econometrica*, 25(1), 53–76.
- Koza, J. R. (1992). *Genetic Programming: On the Programming of Computers
  by Means of Natural Selection*. MIT Press.
- La Cava, W., Orzechowski, P., Burlacu, B., de França, F. O., Virgolin, M.,
  Jin, Y., Kommenda, M., and Moore, J. H. (2021). Contemporary symbolic
  regression methods and their relative performance. In *Proceedings of the
  Neural Information Processing Systems Track on Datasets and Benchmarks*.
- Lodi, A., Martello, S., and Monaci, M. (2002). Two-dimensional packing
  problems: A survey. *European Journal of Operational Research*, 141(2),
  241–252.
- Luke, S. (2017). ECJ then and now. In *Proceedings of the Genetic and
  Evolutionary Computation Conference Companion*, 1223–1230.
- Luke, S., and Panait, L. (2006). A comparison of bloat control methods for
  genetic programming. *Evolutionary Computation*, 14(3), 309–344.
- Mantere, T., and Koljonen, J. (2007). Solving, rating and generating Sudoku
  puzzles with GA. In *IEEE Congress on Evolutionary Computation*,
  1382–1389.
- Matsumoto, M., and Nishimura, T. (1998). Mersenne twister: A
  623-dimensionally equidistributed uniform pseudo-random number generator.
  *ACM Transactions on Modeling and Computer Simulation*, 8(1), 3–30.
- Moscato, P. (1989). *On evolution, search, optimization, genetic algorithms
  and martial arts: Towards memetic algorithms*. Caltech Concurrent
  Computation Program, Report 826.
- Perkis, T. (1994). Stack-based genetic programming. In *Proceedings of the
  First IEEE Conference on Evolutionary Computation*, 148–153.
- Schaffer, J. D., Caruana, R. A., Eshelman, L. J., and Das, R. (1989). A
  study of control parameters affecting online performance of genetic
  algorithms for function optimization. In *Proceedings of the Third
  International Conference on Genetic Algorithms*, 51–60.
- Schmidt, M., and Lipson, H. (2009). Distilling free-form natural laws from
  experimental data. *Science*, 324(5923), 81–85.
- Taillard, É. (1991). Robust taboo search for the quadratic assignment
  problem. *Parallel Computing*, 17(4–5), 443–455.
- Wall, M. (1996). *GAlib: A C++ Library of Genetic Algorithm Components*.
  Mechanical Engineering Department, Massachusetts Institute of Technology.
- Whitley, D. (1989). The GENITOR algorithm and selection pressure: Why
  rank-based allocation of reproductive trials is best. In *Proceedings of
  the Third International Conference on Genetic Algorithms*, 116–121.
- Whitley, D., Gordon, V. S., and Mathias, K. (1994). Lamarckian evolution,
  the Baldwin effect and function optimization. In *Parallel Problem Solving
  from Nature — PPSN III*, LNCS 866, 5–15.
- Wolpert, D. H., and Macready, W. G. (1997). No free lunch theorems for
  optimization. *IEEE Transactions on Evolutionary Computation*, 1(1),
  67–82.

---

## Appendix A. Reproducing the Results

Build from the repository root, then run from `examples/`:

```sh
make
make examples
cd examples
```

**Table 1** (one mode, one seed; repeat for seeds 1–10 and every mode):

```sh
./GA K --seed 1 --report-json /tmp/k.json
```

The report's `result.solution_found`, `result.evaluations` and
`result.final_summary.most_fit[0]` give the Solved, Evaluations and Best
fitness columns.

**Table 2** (packing):

```sh
./GA B --seed 1
./GA B --seed 1 --population 24 --trials 1200 --mutation 0.01
./GA B --seed 1 --no-rotation
```

**Section 6.3** (QAP with local search):

```sh
./GA P --seed 1 --local-search 50
```

**Tables 3 and 4** (regression; repeat for seeds 11–20):

```sh
./GA R --data data/pendulum.csv --seed 11 --report-json /tmp/pendulum.json
```

**Section 5** (reproducibility): build a second copy with
`make CXX=clang++ CXXFLAGS="-O2 -g -std=c++14 -stdlib=libc++" LDFLAGS="-stdlib=libc++"`
and compare the output of the same commands by checksum.

**Coverage:** `make coverage-gcc` from the repository root reports 96.9% line
coverage of the engine and 97.9% overall, from 135 test functions in the two
test suites and 117 command-line checks.
