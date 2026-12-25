---
title: 'GAK: A small, bit-reproducible genetic algorithm framework in C++'
tags:
  - C++
  - genetic algorithms
  - evolutionary computation
  - reproducibility
  - symbolic regression
  - combinatorial optimization
authors:
  - name: Don Molaro
    # TODO: add your ORCID, e.g. orcid: 0000-0000-0000-0000
    affiliation: 1
affiliations:
  # TODO: replace with your affiliation (and optional ROR id)
  - name: Independent Researcher
    index: 1
date: 22 December 2026
bibliography: paper.bib
---

# Summary

Genetic algorithms (GAs) search for good solutions by evolving a population
of candidates: the fitter candidates are selected, recombined and mutated to
form the next generation [@holland1975; @goldberg1989]. GAK is a C++14
library for building and running such searches. It has a small engine of
about 2,100 lines with no dependencies beyond the standard library, and a
narrow problem interface. A problem supplies a fitness function and may
replace initialization, crossover or mutation. The engine owns the search
loop, selection, replacement, termination and reporting.

GAK is built so that a seeded run gives the same result, bit for bit, on
every supported platform. Runs agree across GCC with libstdc++ and Clang
with libc++, and across thread counts. The library ships with fifteen example
problems: function optimization, permutation problems, constraint
satisfaction, two-dimensional bin packing, quadratic assignment, and a full
symbolic regression application. It also includes a browser viewer that
replays a run generation by generation, and a set of course labs.

# Statement of need

Researchers and students who use GAs face two practical problems. The first
is that runs cannot be checked across machines. The C++ standard fixes the
output of `std::mt19937` [@matsumoto1998], but it leaves the algorithms of
`std::uniform_int_distribution`, `std::uniform_real_distribution`,
`std::bernoulli_distribution` and `std::shuffle` to each library
implementation [@iso14882, sec. rand.dist and alg.random.shuffle]. A seeded
GA run on Linux (libstdc++) and the same run on macOS (libc++) can therefore
diverge at the first call to a distribution, and a reported result cannot be
reproduced exactly on another machine. Reproducibility is a recognized
problem in evolutionary computation [@lopezibanez2021], and exact
reproduction across platforms is its strictest form.
Differences in floating-point contraction and unstable sorting cause the
same problem even when the random numbers agree.

The second problem is that general frameworks take time to learn. A
newcomer must learn a large configuration and class system before running a
first experiment, and must trace a lot of code to see what a run actually
did.

GAK addresses both. Every random draw goes through four portable helpers
that consume only raw generator output. The population sort is stable, the
build disables floating-point contraction, and floating-point sums keep a
fixed order. With these four rules, a published seed reproduces the
published run exactly, and a performance change can be verified by
comparing output checksums against the previous release. The engine is
small enough to read in an afternoon, which makes GAK suitable for
teaching. Its problem interface is also rich enough for serious use: the
symbolic regression application, for example, is built entirely on the
public hooks.

The target users are researchers who need GA experiments that others can
re-run exactly, educators who teach evolutionary computation, and engineers
who want a dependency-free C++ GA to embed in other software.

# State of the field

Mature GA and evolutionary computation frameworks exist in several
languages: ECJ in Java [@luke2017], DEAP in Python [@fortin2012],
ParadisEO [@cahon2004] and pagmo [@biscani2020] in C++, and Operon for
symbolic regression in C++ [@burlacu2020]. GAlib [@wall1996] was a widely
used small C++ GA library, but its last release (2.4.7) dates from 2007. These tools offer far
more algorithms than GAK, and GAK does not try to compete with them on
breadth.

GAK differs in one guarantee and in how it was built. Exact reproducibility
across standard libraries cannot be added to a framework from outside,
because it depends on every random draw and every floating-point decision in
the engine and in every operator. Adding it to an existing framework would
mean auditing and changing all of its operators, and would break that
framework's existing seeded results. The guarantee was therefore built into
a new, small engine, where it can be checked in full. The small size also
serves the teaching goal, which large frameworks do not aim at.

# Software design

The engine (`src/`) is organized around two classes. `Population` holds the
candidates and runs the loop. `PopulationProblem` is the problem interface:
two required hooks (`evaluateFitness`, `printCandidate`) and optional hooks
for validation, early stopping, initialization, crossover, mutation,
visualization and per-generation statistics. A genome is a `BaseString` of
fixed or variable length whose genes each take one of a set number of
values, so the same storage serves bit strings, symbol strings and
permutations. The search is configured through one `Settings` structure:
minimization or maximization, roulette, uniform or tournament selection,
three fitness transforms (raw, windowed and rank-based), five replacement
policies (four of them elitist), and optional rejection of duplicates. A run
stops when the evaluation budget is spent, when the problem reports a
solution, or when no child has been accepted for 50 generations.

The main design choice is that a problem owns its representation. When the
generic operators would break a constraint, the problem overrides them, and
the engine does not change. The examples show this three ways. The traveling
salesman and quadratic assignment problems override all three operators,
with order crossover [@davis1985] and swap mutation. The bin-packing example keeps the
generic operators and moves the structure into a random-key decoder
[@bean1994]. Sudoku uses row-preserving operators that never move a given
digit.

The symbolic regression application encodes formulas as variable-length
stack programs [@perkis1994], so that every gene string is a valid formula.
It fits a least-squares coefficient to each additive term, extending linear
scaling [@keijzer2003], and tunes constants by deterministic pattern search
without writing them back to the genome. It runs restarts on threads, and
chooses the final model by cross-validation with the one-standard-error rule
[@breiman1984]. All of this is done through the problem interface.

`Population::execute()` returns a structured result and prints nothing.
Separate reporters write a text summary, a CSV file of per-generation
progress, or a JSON report that records the seed, the settings and one frame
per generation. The single-page viewer (`examples/viewer.html`) plays the
JSON back, with problem-specific views such as tours, boards, packings and
fitted curves.

Correctness is checked by a library test suite, an example test suite and
command-line checks, run on Linux and macOS by continuous integration.
Engine line coverage is about 97%. Performance changes are accepted only if
every seeded output stays byte-identical to the previous release. Under this
rule, run times on the slowest examples fell by 7 to 16 times.

# Example

The program below is a complete GAK application. It evolves a 64-bit genome
toward all ones (the OneMax problem). The problem class supplies the fitness
function, a way to print a candidate, and an exact-solution test that ends
the run early; everything else is the engine's. The settings choose
tournament selection and replace half the population each generation.

```cpp
#include <iostream>
#include "genetic.hh"

// Maximize the number of 1 bits in a 64-bit genome.
class OneMax : public PopulationProblem
{
public:
   double evaluateFitness(const BaseString& genes) override
   {
      int ones = 0;
      for (int i = 0; i < genes.length(); i++) ones += genes.valueAt(i);
      return ones;
   }
   void printCandidate(const BaseString& genes, std::ostream& out) const override
   {
      genes.printBits(out);
   }
   bool hasReachedSolution(const Population&, const BaseString& genes,
                           double fitness) const override
   {
      return fitness == genes.length();
   }
};

int main()
{
   Population::Settings settings;
   settings.chromosomeLength = 64;
   settings.parentSelection = Population::ParentSelectionMode::Tournament;
   settings.deletion = Population::DeletionMode::DeleteHalf;
   settings.useFixedRandomSeed = true;   // same seed, same run, any platform
   settings.randomSeed = 42;

   OneMax problem;
   Population population(settings, problem);
   Population::RunResult result = population.execute();
   std::cout << "best " << result.finalSummary.mostFit.front()
             << " after " << result.evaluations << " evaluations\n";
}
```

It prints `best 64 after 2150 evaluations` under both GCC with libstdc++ and
Clang with libc++. The program is `examples/onemax.cc` in the repository,
and the test suite checks that exact line on Linux and macOS, so the listing
cannot drift from the library.

# Research impact statement

<!-- TODO: JOSS requires realized impact or credible near-term significance,
not aspirational statements. Replace or extend the paragraph below with
concrete evidence: papers or preprints that used GAK, courses that taught
with it, other groups or projects that use it, and links. -->

GAK is the instrument for an accompanying technical report
(`docs/THESIS.md` in the repository) that uses it to measure cross-library
reproducibility on 55 runs, to survey fourteen problems over ten seeds each,
and to evaluate symbolic regression on thirteen datasets. Every number in
that report can be regenerated with the commands in its appendix. The
repository also contains a sequence of course labs (`examples/lab_*.md`) and
a lesson plan that use the framework to teach representation, constraint
handling and model selection.

# AI usage disclosure

<!-- TODO: confirm the tools, versions and scope below before submission. -->

Generative AI tools were used in developing this software and paper.
Anthropic's Claude models, through Claude Code (including Claude Opus 5.5),
assisted with modernizing the original code base, writing tests,
performance work, documentation and course material, and drafting this
paper. The author framed the problem, made the core design decisions
(including the reproducibility rules and the problem interface), and
reviewed, edited and validated all AI-assisted code and text. The author
takes full responsibility for the accuracy of the software and the paper.

# Acknowledgements

<!-- TODO: list any funding, or state that there was none, and thank any
contributors or testers. -->

# References
