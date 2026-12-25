#!/bin/sh
# Black-box tests for the GA command-line runner: exit codes, error
# messages, every mode, and the reports mode R writes. Run from anywhere:
#   examples/check_cli.sh
set -u

cd "$(dirname "$0")"
GA=./GA
WORK="$(mktemp -d "${TMPDIR:-/tmp}/gak-cli.XXXXXX")"
trap 'rm -rf "$WORK"' EXIT INT TERM

failures=0
checks=0

fail() {
  echo "FAIL: $1" >&2
  failures=$((failures + 1))
}

# expect STATUS NEEDLE DESCRIPTION -- COMMAND...
# Runs COMMAND, then checks its exit status and that the combined
# stdout+stderr contains NEEDLE (an empty needle skips the text check).
expect() {
  status="$1"
  needle="$2"
  description="$3"
  shift 4
  checks=$((checks + 1))
  "$@" > "$WORK/out.txt" 2>&1
  actual=$?
  if [ "$actual" -ne "$status" ]; then
    fail "$description: exit status $actual, expected $status"
    return
  fi
  if [ -n "$needle" ] && ! grep -qF -- "$needle" "$WORK/out.txt"; then
    fail "$description: output does not contain '$needle'"
  fi
}

# --- usage and help -----------------------------------------------------
expect 1 "Usage:" "no arguments prints usage and fails" -- $GA
expect 0 "Usage:" "--help prints usage and succeeds" -- $GA --help
expect 0 "--restarts N" "help lists the regression options" -- $GA D --help
expect 0 "--threads N" "help lists the thread option" -- $GA D --help
expect 1 "Usage:" "an unknown mode fails" -- $GA Z --seed 1
expect 1 "Usage:" "an unknown option fails" -- $GA D --bogus 1
expect 1 "Usage:" "an option without a value fails" -- $GA D --seed

# --- strict value parsing -----------------------------------------------
expect 1 "Invalid value for --population: '12abc'" "trailing junk is rejected" -- $GA D --population 12abc
expect 1 "Invalid value for --population: ''" "an empty number is rejected" -- $GA D --population ""
expect 1 "Invalid value for --population: '0'" "population must be positive" -- $GA D --population 0
expect 1 "Invalid value for --trials: '-5'" "trials must be positive" -- $GA D --trials -5
expect 1 "Invalid value for --seed: '-1'" "a negative seed is rejected" -- $GA D --seed -1
expect 1 "Invalid value for --seed: '99999999999'" "an out-of-range seed is rejected" -- $GA D --seed 99999999999
expect 1 "Invalid value for --mutation: '2'" "mutation must be a probability" -- $GA D --mutation 2
expect 1 "Invalid value for --crossover: 'abc'" "crossover must be numeric" -- $GA D --crossover abc
expect 1 "Invalid value for --grid: '0'" "grid must be positive" -- $GA T --grid 0
expect 1 "Invalid value for --selection: 'best'" "an unknown selection is rejected" -- $GA D --selection best
expect 1 "Invalid value for --tournament: '0'" "tournament size must be positive" -- $GA D --tournament 0
expect 1 "Invalid value for --holdout: '1'" "holdout must be below 1" -- $GA R --data data/quadratic.csv --holdout 1
expect 1 "Invalid value for --restarts: '0'" "restarts must be positive" -- $GA R --data data/quadratic.csv --restarts 0
expect 1 "Invalid value for --threads: '0'" "threads must be positive" -- $GA R --data data/quadratic.csv --threads 0
expect 1 "Invalid value for --tuning: '-1'" "tuning must be non-negative" -- $GA R --data data/quadratic.csv --tuning -1
expect 1 "Invalid value for --folds: '-2'" "folds must be non-negative" -- $GA R --data data/quadratic.csv --folds -2
expect 1 "Invalid value for --samples: '-1'" "samples must be non-negative" -- $GA R --data data/quadratic.csv --samples -1
expect 1 "Invalid value for --cv-se: 'x'" "cv-se must be numeric" -- $GA R --data data/quadratic.csv --cv-se x
expect 1 "Invalid value for --cv-se: '-1'" "cv-se must be non-negative" -- $GA R --data data/quadratic.csv --cv-se -1
expect 1 "GA: Too few training rows for the requested cross-validation folds" "too many folds are reported" -- \
  $GA R --data data/pendulum.csv --folds 40

# --- configuration errors are reported, not crashes ---------------------
expect 1 "GA: Deletion mode replaces no individuals" "a population too small for its deletion mode" -- $GA D --population 1
expect 1 "GA: TravelingSalesman grid is too small" "a TSP grid too small for its cities" -- $GA T --grid 3

# --- every mode runs ------------------------------------------------------
for mode in D 6 A S T Q K L G M U C B P; do
  expect 0 "GA parameters:" "mode $mode runs" -- $GA "$mode" --seed 1 --population 24 --trials 120
done
expect 0 "Operation             :: " "--show-settings prints the settings report" -- \
  $GA K --seed 1 --population 12 --trials 24 --show-settings
expect 0 "tournament size   : 3" "--tournament switches selection and prints its size" -- \
  $GA K --seed 1 --population 12 --trials 24 --tournament 3
expect 0 "selection         : random" "--selection random is applied" -- \
  $GA K --seed 1 --population 12 --trials 24 --selection random
expect 0 "mutation          : 0.123" "--mutation is applied" -- \
  $GA K --seed 1 --population 12 --trials 24 --mutation 0.123
expect 0 "crossover         : 0.456" "--crossover is applied" -- \
  $GA K --seed 1 --population 12 --trials 24 --crossover 0.456
expect 1 "Invalid value for --local-search" "negative QAP search budgets are rejected" -- $GA P --local-search -1
expect 1 "Invalid value for --facilities" "QAP facility count must be in range" -- $GA P --facilities 1
expect 1 "Invalid value for --instance-seed" "QAP instance seed must be unsigned" -- $GA P --instance-seed -1
expect 1 "Invalid value for --qap-target" "out-of-range QAP targets are rejected" -- $GA P --qap-target 9007199254740992
expect 1 "Invalid value for --qap-target" "noninteger QAP targets are rejected" -- $GA P --qap-target 1.5
expect 1 "apply only to mode P" "QAP options must not be silently ignored in other modes" -- $GA K --local-search 10
expect 1 "Cannot open QAP data file" "missing QAP files are reported" -- $GA P --data "$WORK/missing.dat"
expect 0 "facilities        : 36" "QAP defaults to a larger instance" -- $GA P --seed 7 --population 12 --trials 24
expect 0 "facilities        : 16" "QAP facility count can be changed" -- $GA P --facilities 16 --seed 7 --population 12 --trials 24
printf '2\n0 5\n2 0\n0 3\n7 0\n' > "$WORK/tiny.dat"
expect 1 "cannot be combined with --data" "QAP generation flags must not be silently ignored for loaded data" -- \
  $GA P --data "$WORK/tiny.dat" --facilities 16
expect 0 "none (budget-limited search)" "loaded QAP data has no invented optimum" -- \
  $GA P --data "$WORK/tiny.dat" --seed 1 --population 12 --trials 24
expect 0 "local swap probes" "QAP hybrid mode runs and exports work counts" -- \
  $GA P --seed 1 --population 24 --trials 240 --local-search 20 --report-json "$WORK/p.json"
expect 0 "evaluation budget exhausted" "An unsolved QAP run reports why it stopped" -- \
  $GA P --seed 7 --population 24 --trials 120
expect 0 "target reached" "A solved QAP run reports success" -- \
  $GA P --data "$WORK/tiny.dat" --qap-target 29 --seed 1 --population 12 --trials 24
checks=$((checks + 1))
grep -qF '"type": "quadratic_assignment"' "$WORK/p.json" || fail "QAP reports should contain layout frames"
checks=$((checks + 1))
grep -qF '"qap_search": { "local_search_budget": 20' "$WORK/p.json" || fail "QAP reports should record hybrid work separately"
checks=$((checks + 1))
[ "$(grep -o '"flow"' "$WORK/p.json" | wc -l)" -eq 1 ] && grep -qF '"qap_instance": { "location_coordinates": [' "$WORK/p.json" ||
  fail "QAP reports should write the instance matrices once, not in every frame"
expect 0 "target cost       : 29" "loaded QAP target is explicit" -- \
  $GA P --data "$WORK/tiny.dat" --qap-target 29 --seed 1 --population 12 --trials 24
printf '3\n0 1234 567\n1234 0 891\n567 891 0\n0 1009 2003\n1009 0 3001\n2003 3001 0\n' > "$WORK/big-qap.dat"
expect 0 "best cost         : 9462692" "large QAP costs print as exact integers" -- \
  $GA P --data "$WORK/big-qap.dat" --seed 1 --population 12 --trials 120
printf '2\n0 5 2\n' > "$WORK/bad-qap.dat"
expect 1 "two complete integer matrices" "truncated QAP files fail cleanly" -- $GA P --data "$WORK/bad-qap.dat"
expect 0 "population        : 12" "--population is applied" -- \
  $GA K --seed 1 --population 12 --trials 24
expect 0 "trials            : 24" "--trials is applied" -- \
  $GA K --seed 1 --population 12 --trials 24

# --- mode R ------------------------------------------------------------------
QUICK="--seed 1 --population 60 --trials 600"
expect 1 "Mode R needs --data" "mode R without data fails" -- $GA R
expect 1 "GA: data/missing.csv: cannot open file" "a missing CSV is reported" -- $GA R --data data/missing.csv
expect 1 "target column 'nope' is not in the header" "an unknown target is reported" -- \
  $GA R --data data/pendulum.csv --target nope
printf 'x,y\n1,2\n3,oops\n4,5\n' > "$WORK/bad.csv"
expect 1 "bad.csv:3: column 'y' has a non-numeric value 'oops'" "a malformed CSV row is reported with its line" -- \
  $GA R --data "$WORK/bad.csv"
expect 0 "period_s ~= " "mode R prints a fitted formula" -- $GA R --data data/pendulum.csv $QUICK
expect 0 "Restart 2 (seed " "mode R reports each restart" -- $GA R --data data/pendulum.csv $QUICK --restarts 2
expect 0 "Best restart seed:" "mode R reports the chosen restart" -- $GA R --data data/pendulum.csv $QUICK --restarts 2
expect 0 "Selected by 5-fold cross-validation" "mode R reports the cross-validated choice" -- \
  $GA R --data data/pendulum.csv $QUICK --restarts 1
expect 0 "cv folds          : 3" "--folds is applied" -- $GA R --data data/pendulum.csv $QUICK --restarts 1 --folds 3
expect 0 "Selected by 3-fold cross-validation" "--folds changes the selection" -- \
  $GA R --data data/pendulum.csv $QUICK --restarts 1 --folds 3
expect 0 "cv folds          : 0" "--folds 0 turns selection off" -- $GA R --data data/pendulum.csv $QUICK --restarts 1 --folds 0
expect 0 "Selected by 5-fold" "--cv-se is accepted" -- $GA R --data data/pendulum.csv $QUICK --restarts 1 --cv-se 0.5
expect 0 "restarts          : 1" "--restarts is applied" -- $GA R --data data/pendulum.csv $QUICK --restarts 1
# Restarts run on threads; the thread count must not change any result.
checks=$((checks + 1))
$GA R --data data/two_input.csv $QUICK --restarts 3 --threads 1 > "$WORK/threads1.txt" 2>&1
$GA R --data data/two_input.csv $QUICK --restarts 3 --threads 3 > "$WORK/threads3.txt" 2>&1
if ! cmp -s "$WORK/threads1.txt" "$WORK/threads3.txt"; then
  fail "--threads changed the output of mode R"
fi
expect 0 "test rows         : 0" "--holdout 0 keeps every row for training" -- \
  $GA R --data data/pendulum.csv $QUICK --restarts 1 --holdout 0
expect 0 "inputs            : x1 x2" "multi-input CSVs are supported" -- \
  $GA R --data data/two_input.csv $QUICK --restarts 1
expect 0 " of 5 inputs: " "mode R reports which inputs a formula uses" -- \
  $GA R --data data/five_inputs.csv $QUICK --restarts 1
expect 0 "trials            : 45000" "the default budget grows with the number of inputs" -- \
  $GA R --data data/five_inputs.csv --seed 1 --population 20 --restarts 1 --tuning 0 --folds 0 --samples 0
expect 0 "trials            : 15000" "one or two inputs keep the base budget" -- \
  $GA R --data data/two_input.csv --seed 1 --population 20 --restarts 1 --tuning 0 --folds 0 --samples 0
expect 0 "target            : length_m" "--target selects the output column" -- \
  $GA R --data data/pendulum.csv --target length_m $QUICK --restarts 1 --tuning 0

expect 0 "" "mode R writes reports" -- \
  $GA R --data data/quadratic.csv $QUICK --restarts 1 --report-json "$WORK/r.json" --report-csv "$WORK/r.csv"
checks=$((checks + 1))
grep -qF '"type": "regression"' "$WORK/r.json" || fail "the JSON report should contain a regression visualization"
checks=$((checks + 1))
grep -qF '"selected": { "archived_sizes": ' "$WORK/r.json" || fail "the JSON report should record the selected formula"
checks=$((checks + 1))
grep -qF '"type": "regression_sample"' "$WORK/r.json" || fail "mode R reports should sample population members by default"
checks=$((checks + 1))
grep -qF '"population_summary": { "members": 60, "input_usage": [' "$WORK/r.json" ||
  fail "mode R reports should count input usage across the population"
expect 0 "" "a multi-input mode R run writes a report" -- \
  $GA R --data data/two_input.csv $QUICK --restarts 1 --report-json "$WORK/two.json"
checks=$((checks + 1))
grep -qF '"effects": [{ "input": "x1", "curve": [' "$WORK/two.json" ||
  fail "multi-input reports should include an effect curve per input"
checks=$((checks + 1))
grep -qF '"terms": [{ "text": ' "$WORK/two.json" || fail "multi-input reports should include term shares"
checks=$((checks + 1))
grep -qF '"generation": 0,' "$WORK/r.json" || fail "reports should start with generation 0, the initial population"
expect 0 "" "--samples 0 writes reports without samples" -- \
  $GA R --data data/quadratic.csv $QUICK --restarts 1 --samples 0 --report-json "$WORK/r0.json"
checks=$((checks + 1))
! grep -qF '"type": "regression_sample"' "$WORK/r0.json" || fail "--samples 0 should record no samples"
expect 0 "" "--samples works in other modes" -- \
  $GA Q --seed 1 --population 24 --trials 120 --samples 3 --report-json "$WORK/q.json"
expect 0 "Packing: sheets=" "mode B exports packing reports" -- \
  $GA B --seed 1 --population 24 --trials 120 --report-json "$WORK/b.json" --report-csv "$WORK/b.csv"
checks=$((checks + 1))
grep -qF '"type": "bin_packing"' "$WORK/b.json" || fail "mode B should export positioned rectangles"
expect 0 "area lower bound  : 3 sheets" "mode B defaults to the 22-part instance" -- \
  $GA B --seed 1 --population 24 --trials 120
expect 0 "parts             : 12" "mode B reads a parts file" -- \
  $GA B --data data/packing_small.parts --seed 1 --population 24 --trials 120
expect 0 "rotation          : disabled" "--no-rotation is applied" -- \
  $GA B --no-rotation --seed 1 --population 24 --trials 120
expect 1 "--no-rotation applies only to mode B" "--no-rotation is rejected elsewhere" -- $GA K --no-rotation
printf 'sheet 10 10\n4 3 0\n' > "$WORK/bad.parts"
expect 1 "bad.parts:2: count must be positive" "bad parts files fail with their line" -- \
  $GA B --data "$WORK/bad.parts"
expect 1 "Cannot open parts file" "missing parts files are reported" -- $GA B --data "$WORK/missing.parts"
checks=$((checks + 1))
head -n 1 "$WORK/b.csv" | grep -qx "generation,evaluations,best_fitness,worst_fitness" ||
  fail "mode B should export a generation trace"
checks=$((checks + 1))
grep -qF '{ "rank": 23, "fitness": ' "$WORK/q.json" || fail "--samples 3 should sample the worst member (rank 23 of 24)"
checks=$((checks + 1))
head -n 1 "$WORK/r.csv" | grep -qx "generation,evaluations,best_fitness,worst_fitness" ||
  fail "the CSV report should start with its header"

expect 1 "Failed to open JSON report path" "an unwritable report path is reported" -- \
  $GA K --seed 1 --population 12 --trials 24 --report-json "$WORK/no/such/dir/r.json"
expect 1 "Failed to open CSV report path" "an unwritable CSV path is reported" -- \
  $GA K --seed 1 --population 12 --trials 24 --report-csv "$WORK/no/such/dir/r.csv"

$GA R --data data/pendulum.csv $QUICK --restarts 1 --folds 0 > "$WORK/nofolds.txt" 2>&1
checks=$((checks + 1))
! grep -qF "Selected by" "$WORK/nofolds.txt" || fail "--folds 0 should not print a cross-validated selection"

# Fixed seeds reproduce mode R exactly, restarts included.
$GA R --data data/sine_trend.csv $QUICK --restarts 2 > "$WORK/first.txt" 2>&1
$GA R --data data/sine_trend.csv $QUICK --restarts 2 > "$WORK/second.txt" 2>&1
checks=$((checks + 1))
cmp -s "$WORK/first.txt" "$WORK/second.txt" || fail "a fixed seed should reproduce a mode R run exactly"

# --- the minimal example printed in the JOSS paper ---------------------------

# The exact line pins the seeded run, so CI on Linux (libstdc++) and macOS
# (libc++) also checks that it is the same on both standard libraries.
expect 0 "best 64 after 2150 evaluations" "onemax example solves its problem reproducibly" -- ./onemax

if [ "$failures" -ne 0 ]; then
  echo "$failures of $checks CLI checks failed" >&2
  exit 1
fi
echo "All $checks CLI checks passed"
