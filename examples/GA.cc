#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <memory>
#include <random>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <exception>
#include <atomic>

#include <genetic.hh>

#include "alpha.hh"
#include "dome.hh"
#include "f6.hh"
#include "graphcoloring.hh"
#include "knapsack.hh"
#include "binpacking.hh"
#include "qap.hh"
#include "except.hh"
#include "latinsquare.hh"
#include "nqueens.hh"
#include "spell.hh"
#include "sudoku.hh"
#include "sudoku_constrained.hh"
#include "timetable.hh"
#include "ts.hh"
#include "population_report.hh"
#include "dataset.hh"
#include "regression.hh"

namespace
{
const int kKnapsackWeights[] = {2, 3, 5, 7, 1, 4, 1, 6, 9, 8, 3, 5};
const int kKnapsackValues[] = {6, 5, 8, 9, 6, 7, 3, 7, 12, 10, 4, 8};
const int kSudokuPuzzle[] = {
  5, 3, 0, 0, 7, 0, 0, 0, 0,
  6, 0, 0, 1, 9, 5, 0, 0, 0,
  0, 9, 8, 0, 0, 0, 0, 6, 0,
  8, 0, 0, 0, 6, 0, 0, 0, 3,
  4, 0, 0, 8, 0, 3, 0, 0, 1,
  7, 0, 0, 0, 2, 0, 0, 0, 6,
  0, 6, 0, 0, 0, 0, 2, 8, 0,
  0, 0, 0, 4, 1, 9, 0, 0, 5,
  0, 0, 0, 0, 8, 0, 0, 7, 9
};

struct CliOptions
{
  std::string mode;
  bool helpRequested = false;
  bool showSettings = false;
  bool noRotation = false;
  bool seedProvided = false;
  unsigned int seed = 0;
  bool populationProvided = false;
  int population = 0;
  bool trialsProvided = false;
  int trials = 0;
  bool mutationProvided = false;
  double mutation = 0.0;
  bool crossoverProvided = false;
  double crossover = 0.0;
  bool gridProvided = false;
  int grid = 0;
  std::string reportJsonPath;
  std::string reportCsvPath;
  std::string dataPath;
  int localSearchBudget = 0;
  bool localSearchProvided = false;
  long long qapTarget = -1;
  bool qapTargetProvided = false;
  int facilities = 36;
  bool facilitiesProvided = false;
  unsigned int instanceSeed = 42;
  bool instanceSeedProvided = false;
  std::string targetColumn;
  bool holdoutProvided = false;
  double holdout = 0.0;
  bool foldsProvided = false;
  int folds = 0;
  bool cvStandardErrorsProvided = false;
  double cvStandardErrors = 0.0;
  bool tuningProvided = false;
  int tuning = 0;
  bool restartsProvided = false;
  int restarts = 0;
  bool threadsProvided = false;
  int threads = 0;
  bool samplesProvided = false;
  int samples = 0;
  bool selectionProvided = false;
  Population::ParentSelectionMode selection = Population::ParentSelectionMode::RouletteWheel;
  bool tournamentProvided = false;
  int tournament = 0;
};

void printSectionHeading(const std::string& title)
{
  std::cout << title << '\n';
}

void printLabeledLine(const std::string& label, const std::string& value)
{
  std::cout << "  " << std::left << std::setw(18) << label << ": " << value << '\n';
}

void printLabeledLine(const std::string& label, int value)
{
  std::cout << "  " << std::left << std::setw(18) << label << ": " << value << '\n';
}

void printLabeledLine(const std::string& label, double value)
{
  std::cout << "  " << std::left << std::setw(18) << label << ": " << value << '\n';
}

void finishInputSection()
{
  std::cout << std::flush;
}

void printSudokuPuzzle()
{
  printSectionHeading("Problem input:");
  std::cout << "Sudoku givens:\n";
  for (int row = 0 ; row < 9 ; row++)
  {
    for (int column = 0 ; column < 9 ; column++)
    {
      const int value = kSudokuPuzzle[(row * 9) + column];
      std::cout << (value == 0 ? '.' : static_cast<char>('0' + value));
      if (column == 2 || column == 5)
      {
        std::cout << " | ";
      }
      else if (column + 1 < 9)
      {
        std::cout << ' ';
      }
    }
    std::cout << '\n';
    if (row == 2 || row == 5)
    {
      std::cout << "------+-------+------\n";
    }
  }
  std::cout << '\n';
  finishInputSection();
}

void printDomeInput()
{
  printSectionHeading("Problem input:");
  printLabeledLine("problem", "Dome objective");
  printLabeledLine("encoding", "16 bits for X, 16 bits for Y");
  printLabeledLine("scaling", "decoded coordinates / 100");
  std::cout << '\n';
  finishInputSection();
}

void printF6Input()
{
  printSectionHeading("Problem input:");
  printLabeledLine("problem", "F6 objective");
  printLabeledLine("encoding", "22 bits for X, 22 bits for Y");
  printLabeledLine("scaling", "each axis mapped linearly onto [-100, 100]");
  std::cout << '\n';
  finishInputSection();
}

void printAlphaInput()
{
  printSectionHeading("Problem input:");
  printLabeledLine("target", "sorted 26-letter alphabet");
  printLabeledLine("symbols", "a b c d e f g h i j k l m");
  printLabeledLine("", "n o p q r s t u v w x y z");
  std::cout << '\n';
  finishInputSection();
}

void printSpellInput()
{
  printSectionHeading("Problem input:");
  printLabeledLine("target word", "egghead");
  printLabeledLine("alphabet", "a-z");
  std::cout << '\n';
  finishInputSection();
}

void printNQueensInput()
{
  printSectionHeading("Problem input:");
  printLabeledLine("board", "8x8");
  printLabeledLine("encoding", "one queen per column");
  printLabeledLine("gene meaning", "row index for each column");
  std::cout << '\n';
  finishInputSection();
}

void printKnapsackInput()
{
  printSectionHeading("Problem input:");
  printLabeledLine("capacity", 35);
  std::cout << "  items:\n";
  for (int i = 0 ; i < 12 ; i++)
  {
    std::cout << "    "
              << std::left << std::setw(8) << ("item " + std::to_string(i))
              << " weight=" << std::setw(2) << kKnapsackWeights[i]
              << " value=" << kKnapsackValues[i] << '\n';
  }
  std::cout << '\n';
  finishInputSection();
}

void printLatinSquareInput()
{
  printSectionHeading("Problem input:");
  printLabeledLine("board", "5x5 Latin square");
  printLabeledLine("symbols", "0 1 2 3 4");
  std::cout << '\n';
  finishInputSection();
}

void printGraphColoringInput()
{
  printSectionHeading("Problem input:");
  printLabeledLine("problem", "3-color graph coloring");
  printLabeledLine("nodes", "A B C D E F G H I J K L M N O P");
  printLabeledLine("colors", "red green blue");
  printLabeledLine("edges", "A-B B-C A-C B-D C-D C-E D-E D-F E-F D-G");
  printLabeledLine("", "F-G D-H F-H E-I F-I E-J I-J D-K E-K C-L");
  printLabeledLine("", "E-L I-M J-M E-N J-N E-O L-O C-P L-P");
  std::cout << '\n';
  finishInputSection();
}

void printTimetableInput()
{
  printSectionHeading("Problem input:");
  printLabeledLine("problem", "course timetabling");
  printLabeledLine("slots", "0 1 2 3");
  printLabeledLine("courses", "Calculus Physics Chemistry Biology");
  printLabeledLine("", "History Literature Economics Programming");
  printLabeledLine("hard conflicts", "Calc-Phys Calc-Bio Phys-Chem");
  printLabeledLine("", "Phys-Prog Chem-Hist Chem-Econ");
  printLabeledLine("", "Bio-Lit Bio-Prog Hist-Econ Lit-Prog");
  printLabeledLine("soft goal", "match preferred slot for each course");
  std::cout << '\n';
  finishInputSection();
}

const char* operationLabel(Population::OperationMode mode)
{
  return mode == Population::OperationMode::Minimize ? "minimize" : "maximize";
}

const char* reproductionLabel(Population::ReproductionMode mode)
{
  return mode == Population::ReproductionMode::DisallowDuplicates ? "disallow-duplicates" : "allow-duplicates";
}

const char* selectionLabel(Population::ParentSelectionMode mode)
{
  switch (mode)
  {
  case Population::ParentSelectionMode::Random: return "random";
  case Population::ParentSelectionMode::Tournament: return "tournament";
  default: return "roulette";
  }
}

const char* deletionLabel(Population::DeletionMode mode)
{
  switch (mode)
  {
    case Population::DeletionMode::DeleteAll: return "delete-all";
    case Population::DeletionMode::DeleteAllButBest: return "delete-all-but-best";
    case Population::DeletionMode::DeleteHalf: return "delete-half";
    case Population::DeletionMode::DeleteQuarter: return "delete-quarter";
    case Population::DeletionMode::DeleteLast: return "delete-last";
  }
  return "unknown";
}

const char* fitnessLabel(Population::FitnessMode mode)
{
  switch (mode)
  {
    case Population::FitnessMode::Evaluation: return "evaluation";
    case Population::FitnessMode::Windowed: return "windowed";
    case Population::FitnessMode::LinearNormalized: return "linear-normalized";
  }
  return "unknown";
}

const char* variableLengthLabel(Population::VariableLengthMode mode)
{
  return mode == Population::VariableLengthMode::Variable ? "variable" : "fixed";
}

void printGaParameters(const Population::Settings& settings)
{
  printSectionHeading("GA parameters:");
  printLabeledLine("operation", operationLabel(settings.operation));
  printLabeledLine("population", settings.numberOfIndividuals);
  printLabeledLine("trials", settings.numberOfTrials);
  printLabeledLine("chromosome length", settings.chromosomeLength);
  printLabeledLine("base states", settings.baseStates);
  printLabeledLine("mutation", settings.bitMutationRate);
  printLabeledLine("crossover", settings.crossOverRate);
  printLabeledLine("reproduction", reproductionLabel(settings.reproduction));
  printLabeledLine("selection", selectionLabel(settings.parentSelection));
  if (settings.parentSelection == Population::ParentSelectionMode::Tournament)
  {
    printLabeledLine("tournament size", settings.tournamentSize);
  }
  printLabeledLine("deletion", deletionLabel(settings.deletion));
  printLabeledLine("fitness", fitnessLabel(settings.fitness));
  printLabeledLine("length mode", variableLengthLabel(settings.variableLength));
  if (settings.useFixedRandomSeed)
  {
    printLabeledLine("seed", std::to_string(settings.randomSeed) + " (fixed)");
  }
  else
  {
    printLabeledLine("seed", "generated at runtime");
  }
  std::cout << '\n';
  finishInputSection();
}

Population::Settings make_dome_options()
{
  Population::Settings options;
  options.operation = Population::OperationMode::Minimize;
  options.numberOfIndividuals = 100;
  options.numberOfTrials = 4000;
  options.chromosomeLength = 32;
  options.bitMutationRate = 0.008;
  options.crossOverRate = 0.65;
  options.reproduction = Population::ReproductionMode::DisallowDuplicates;
  options.parentSelection = Population::ParentSelectionMode::RouletteWheel;
  options.deletion = Population::DeletionMode::DeleteHalf;
  options.fitness = Population::FitnessMode::LinearNormalized;
  options.variableLength = Population::VariableLengthMode::Fixed;
  options.baseStates = 2;
  return options;
}

Population::Settings make_f6_options()
{
  Population::Settings options = make_dome_options();
  options.numberOfTrials = 5000;
  options.chromosomeLength = 44;
  return options;
}

Population::Settings make_alpha_options()
{
  Population::Settings options;
  options.operation = Population::OperationMode::Maximize;
  options.numberOfIndividuals = 1000;
  options.numberOfTrials = 160000;
  options.chromosomeLength = 26;
  options.bitMutationRate = 0.008;
  options.crossOverRate = 0.65;
  options.reproduction = Population::ReproductionMode::DisallowDuplicates;
  options.parentSelection = Population::ParentSelectionMode::RouletteWheel;
  options.deletion = Population::DeletionMode::DeleteHalf;
  options.fitness = Population::FitnessMode::LinearNormalized;
  options.variableLength = Population::VariableLengthMode::Fixed;
  options.baseStates = 26;
  return options;
}

Population::Settings make_spell_options()
{
  Population::Settings options;
  options.operation = Population::OperationMode::Maximize;
  options.numberOfIndividuals = 100;
  options.numberOfTrials = 8000;
  options.chromosomeLength = 7;
  options.bitMutationRate = 0.008;
  options.crossOverRate = 0.65;
  options.reproduction = Population::ReproductionMode::DisallowDuplicates;
  options.parentSelection = Population::ParentSelectionMode::RouletteWheel;
  options.deletion = Population::DeletionMode::DeleteHalf;
  options.fitness = Population::FitnessMode::LinearNormalized;
  options.variableLength = Population::VariableLengthMode::Variable;
  options.baseStates = 26;
  return options;
}

Population::Settings make_traveling_salesman_options()
{
  Population::Settings options;
  options.operation = Population::OperationMode::Minimize;
  options.numberOfIndividuals = 500;
  options.numberOfTrials = 200000;
  options.chromosomeLength = 26;
  options.bitMutationRate = 0.008;
  options.crossOverRate = 0.65;
  options.reproduction = Population::ReproductionMode::DisallowDuplicates;
  options.parentSelection = Population::ParentSelectionMode::RouletteWheel;
  options.deletion = Population::DeletionMode::DeleteHalf;
  options.fitness = Population::FitnessMode::LinearNormalized;
  options.variableLength = Population::VariableLengthMode::Fixed;
  options.baseStates = 26;
  return options;
}

Population::Settings make_nqueens_options()
{
  Population::Settings options;
  options.operation = Population::OperationMode::Maximize;
  options.numberOfIndividuals = 250;
  options.numberOfTrials = 15000;
  options.chromosomeLength = 8;
  options.bitMutationRate = 0.015;
  options.crossOverRate = 0.75;
  options.reproduction = Population::ReproductionMode::DisallowDuplicates;
  options.parentSelection = Population::ParentSelectionMode::RouletteWheel;
  options.deletion = Population::DeletionMode::DeleteHalf;
  options.fitness = Population::FitnessMode::LinearNormalized;
  options.variableLength = Population::VariableLengthMode::Fixed;
  options.baseStates = 8;
  return options;
}

Population::Settings make_knapsack_options()
{
  Population::Settings options;
  options.operation = Population::OperationMode::Maximize;
  options.numberOfIndividuals = 150;
  options.numberOfTrials = 12000;
  options.chromosomeLength = 12;
  options.bitMutationRate = 0.01;
  options.crossOverRate = 0.70;
  options.reproduction = Population::ReproductionMode::DisallowDuplicates;
  options.parentSelection = Population::ParentSelectionMode::RouletteWheel;
  options.deletion = Population::DeletionMode::DeleteHalf;
  options.fitness = Population::FitnessMode::LinearNormalized;
  options.variableLength = Population::VariableLengthMode::Fixed;
  options.baseStates = 2;
  return options;
}

Population::Settings make_latin_square_options()
{
  Population::Settings options;
  options.operation = Population::OperationMode::Maximize;
  options.numberOfIndividuals = 250;
  options.numberOfTrials = 15000;
  options.chromosomeLength = 25;
  options.bitMutationRate = 0.02;
  options.crossOverRate = 0.75;
  options.reproduction = Population::ReproductionMode::DisallowDuplicates;
  options.parentSelection = Population::ParentSelectionMode::RouletteWheel;
  options.deletion = Population::DeletionMode::DeleteHalf;
  options.fitness = Population::FitnessMode::LinearNormalized;
  options.variableLength = Population::VariableLengthMode::Fixed;
  options.baseStates = 5;
  return options;
}

Population::Settings make_sudoku_options()
{
  Population::Settings options;
  options.operation = Population::OperationMode::Maximize;
  options.numberOfIndividuals = 400;
  options.numberOfTrials = 20000;
  options.chromosomeLength = 81;
  options.bitMutationRate = 0.02;
  options.crossOverRate = 0.75;
  options.reproduction = Population::ReproductionMode::DisallowDuplicates;
  options.parentSelection = Population::ParentSelectionMode::RouletteWheel;
  options.deletion = Population::DeletionMode::DeleteHalf;
  options.fitness = Population::FitnessMode::LinearNormalized;
  options.variableLength = Population::VariableLengthMode::Fixed;
  options.baseStates = 9;
  return options;
}

Population::Settings make_constrained_sudoku_options()
{
  Population::Settings options = make_sudoku_options();
  options.numberOfIndividuals = 250;
  options.numberOfTrials = 12000;
  options.bitMutationRate = 0.05;
  options.crossOverRate = 0.80;
  return options;
}

const int kDefaultRegressionRestarts = 4;

Population::Settings make_regression_options(int alphabetSize, int inputCount)
{
  Population::Settings options;
  options.operation = Population::OperationMode::Minimize;
  options.numberOfIndividuals = 400;
  // Per restart (4 restarts by default). More inputs mean a larger search
  // space: 15000 trials for each pair of inputs, so 1-2 inputs get 15000 and
  // 10 inputs get 75000.
  options.numberOfTrials = 15000 * std::max(1, (inputCount + 1) / 2);
  options.chromosomeLength = SymbolicRegression::Config().maximumInitialLength;
  options.bitMutationRate = 0.04;
  options.crossOverRate = 0.8;
  options.reproduction = Population::ReproductionMode::DisallowDuplicates;
  options.parentSelection = Population::ParentSelectionMode::RouletteWheel;
  options.deletion = Population::DeletionMode::DeleteHalf;
  options.fitness = Population::FitnessMode::LinearNormalized;
  options.variableLength = Population::VariableLengthMode::Variable;
  options.baseStates = alphabetSize;
  options.reportSampleSize = 6; // show the population's spread, not just its best
  return options;
}

void printRegressionInput(const SymbolicRegression& regression)
{
  const Dataset& data = regression.dataset();
  std::string inputs;
  for (int i = 0 ; i < data.inputCount() ; i++)
  {
    inputs += (i > 0 ? " " : "") + data.inputNames[i];
  }
  printSectionHeading("Problem input:");
  printLabeledLine("problem", "symbolic regression");
  printLabeledLine("data", data.source);
  printLabeledLine("rows", data.rowCount());
  printLabeledLine("inputs", inputs);
  printLabeledLine("target", data.targetName);
  printLabeledLine("train rows", regression.trainRowCount());
  printLabeledLine("cv folds", regression.crossValidationFolds());
  printLabeledLine("test rows", regression.testRowCount());
  printLabeledLine("operators", "+ - * / sin cos exp log sqrt ^2 neg");
  printLabeledLine("constants", "0.1 0.5 1 2 3 5 10");
  std::cout << '\n';
  finishInputSection();
}

Population::Settings make_graph_coloring_options()
{
  Population::Settings options;
  options.operation = Population::OperationMode::Maximize;
  options.numberOfIndividuals = 120;
  options.numberOfTrials = 20000;
  options.chromosomeLength = GraphColoring::kNodeCount;
  options.bitMutationRate = 0.02;
  options.crossOverRate = 0.75;
  options.reproduction = Population::ReproductionMode::DisallowDuplicates;
  options.parentSelection = Population::ParentSelectionMode::RouletteWheel;
  options.deletion = Population::DeletionMode::DeleteHalf;
  options.fitness = Population::FitnessMode::LinearNormalized;
  options.variableLength = Population::VariableLengthMode::Fixed;
  options.baseStates = 3;
  return options;
}

Population::Settings make_timetable_options()
{
  Population::Settings options;
  options.operation = Population::OperationMode::Maximize;
  options.numberOfIndividuals = 150;
  options.numberOfTrials = 9000;
  options.chromosomeLength = 8;
  options.bitMutationRate = 0.02;
  options.crossOverRate = 0.75;
  options.reproduction = Population::ReproductionMode::DisallowDuplicates;
  options.parentSelection = Population::ParentSelectionMode::RouletteWheel;
  options.deletion = Population::DeletionMode::DeleteHalf;
  options.fitness = Population::FitnessMode::LinearNormalized;
  options.variableLength = Population::VariableLengthMode::Fixed;
  options.baseStates = 4;
  return options;
}

void usage(std::ostream& out)
{
  out << "Usage:\n";
  out << "  GA MODE [options]\n";
  out << "  GA --help\n\n";
  out << "Modes:\n";
  out << "  D   Dome function minimization (binary chromosome)\n";
  out << "  6   F6 function minimization (binary chromosome)\n";
  out << "  A   Alphabet: sort the 26 letters\n";
  out << "  S   Spell a target word (variable-length chromosome)\n";
  out << "  T   Traveling salesman: shortest path through the listed cities\n";
  out << "  Q   8 queens\n";
  out << "  K   Knapsack\n";
  out << "  B   2D bin packing / guillotine cutting stock\n";
  out << "  P   Quadratic assignment (generated grid or --data QAPLIB file)\n";
  out << "  L   Latin square\n";
  out << "  G   Graph coloring\n";
  out << "  M   Timetable scheduling\n";
  out << "  U   Sudoku with the generic operators\n";
  out << "  C   Sudoku with constraint-aware operators\n";
  out << "  R   Symbolic regression: find a formula for a CSV of measurements (needs --data)\n\n";
  out << "Every option except --no-rotation, --show-settings and --help takes a value.\n\n";
  out << "GA options (every mode):\n";
  out << "  --seed N          Fixed random seed; the same seed repeats the run exactly\n";
  out << "  --population N    Population size\n";
  out << "  --trials N        Evaluation budget (per restart in mode R)\n";
  out << "  --mutation R      Mutation rate per gene, 0 to 1\n";
  out << "  --crossover R     Crossover rate, 0 to 1\n";
  out << "  --selection S     Parent selection: roulette, random or tournament\n";
  out << "  --tournament N    Tournament size (implies --selection tournament)\n";
  out << "  --grid N          Mode T: cities are placed at coordinates 0 to N-1\n\n";
  out << "Bin packing (mode B):\n";
  out << "  --data P          Parts file: a 'sheet W H' line, then 'W H [COUNT]' per part type\n";
  out << "                    (default: the built-in instance)\n";
  out << "  --no-rotation     Do not rotate parts by 90 degrees\n\n";
  out << "Quadratic assignment (mode P):\n";
  out << "  --data P          Load a QAPLIB-format matrix file instead of generating a problem\n";
  out << "  --local-search N  Maximum swap probes per child (0 = plain GA, default)\n";
  out << "  --qap-target N    Stop at cost <= N; loaded data has no target by default\n";
  out << "  --facilities N    Generated grid size (default 36, range 2..2048)\n";
  out << "  --instance-seed N Seed for generated problem data (default 42)\n\n";
  out << "Symbolic regression (mode R):\n";
  out << "  --data P          CSV with a header row and numeric values (required)\n";
  out << "  --target NAME     Column to predict (default: the last column)\n";
  out << "  --holdout R       Share of rows held out for testing (default 0.25)\n";
  out << "  --folds N         Cross-validation folds for choosing the final formula\n";
  out << "                    (default 5; 0 reports the GA's best training fit instead)\n";
  out << "  --cv-se R         Choose the smallest formula within R standard errors of the best\n";
  out << "                    cross-validated error (default 1; lower favours richer formulas)\n";
  out << "  --restarts N      Independent runs; the best training fit is reported (default 4)\n";
  out << "  --threads N       Restarts run at once (default: one per CPU core); results are\n";
  out << "                    the same for any value\n";
  out << "  --tuning N        Constant-tuning evaluations per formula (default 40, 0 = off)\n\n";
  out << "Reports:\n";
  out << "  --report-json P   Write a JSON run report to P (open it in viewer.html)\n";
  out << "  --report-csv P    Write per-generation progress as CSV to P\n";
  out << "  --samples N       Population members recorded per generation in reports, at evenly\n";
  out << "                    spaced fitness ranks (default 6 in mode R, 0 otherwise)\n";
  out << "  --show-settings   Print the resolved settings report before the final summary\n";
  out << "  --help            Show this help\n\n";
  out << "Environment:\n";
  out << "  GAK_VERBOSE       Set to any value to print every generation's progress (it is also\n";
  out << "                    printed whenever a report is written)\n\n";
  out << "Examples:\n";
  out << "  GA K --seed 1\n";
  out << "  GA T --seed 1 --grid 200 --report-json /tmp/tsp.json\n";
  out << "  GA R --data data/pendulum.csv --seed 1\n";
}

// Strict parsers: the whole string must be a number in range. Empty
// strings, trailing junk ("12abc"), overflow and negative unsigned values
// ("-1" would otherwise wrap to 4294967295) are all rejected.
bool parseInt(const std::string& text, int& value)
{
  if (text.empty() || std::isspace(static_cast<unsigned char>(text[0])))
  {
    return false;
  }
  errno = 0;
  char* end = nullptr;
  const long parsed = std::strtol(text.c_str(), &end, 10);
  if (errno != 0 || *end != '\0' ||
      parsed < std::numeric_limits<int>::min() || parsed > std::numeric_limits<int>::max())
  {
    return false;
  }
  value = static_cast<int>(parsed);
  return true;
}

bool parsePositiveInt(const std::string& text, int& value)
{
  return parseInt(text, value) && value > 0;
}

bool parseUnsigned(const std::string& text, unsigned int& value)
{
  if (text.empty() || !std::isdigit(static_cast<unsigned char>(text[0])))
  {
    return false;
  }
  errno = 0;
  char* end = nullptr;
  const unsigned long long parsed = std::strtoull(text.c_str(), &end, 10);
  if (errno != 0 || *end != '\0' || parsed > std::numeric_limits<unsigned int>::max())
  {
    return false;
  }
  value = static_cast<unsigned int>(parsed);
  return true;
}

bool parseProbability(const std::string& text, double& value)
{
  if (text.empty() || std::isspace(static_cast<unsigned char>(text[0])))
  {
    return false;
  }
  errno = 0;
  char* end = nullptr;
  const double parsed = std::strtod(text.c_str(), &end);
  if (errno != 0 || *end != '\0' || !(parsed >= 0.0 && parsed <= 1.0))
  {
    return false;
  }
  value = parsed;
  return true;
}

bool parseNonNegativeDouble(const std::string& text, double& value)
{
  if (text.empty() || std::isspace(static_cast<unsigned char>(text[0])))
  {
    return false;
  }
  errno = 0;
  char* end = nullptr;
  const double parsed = std::strtod(text.c_str(), &end);
  if (errno != 0 || *end != '\0' || !(parsed >= 0.0) || !std::isfinite(parsed))
  {
    return false;
  }
  value = parsed;
  return true;
}

bool reportInvalidValue(const std::string& option, const std::string& value, const char* expected)
{
  std::cerr << "Invalid value for " << option << ": '" << value << "' (expected " << expected << ")\n";
  return false;
}

bool parseCliOptions(int argc, char* argv[], CliOptions& options)
{
  if (argc < 2)
  {
    return false;
  }

  options.mode = argv[1];
  if (options.mode == "--help")
  {
    options.helpRequested = true;
    return false;
  }

  for (int i = 2 ; i < argc ; i++)
  {
    const std::string arg = argv[i];
    if (arg == "--help")
    {
      options.helpRequested = true;
      return false;
    }
    if (arg == "--no-rotation")
    {
      options.noRotation = true;
      continue;
    }
    if (arg == "--show-settings")
    {
      options.showSettings = true;
      continue;
    }
    if (i + 1 >= argc)
    {
      return false;
    }

    const std::string value = argv[++i];
    if (arg == "--seed")
    {
      options.seedProvided = parseUnsigned(value, options.seed);
      if (!options.seedProvided) return reportInvalidValue(arg, value, "an integer from 0 to 4294967295");
    }
    else if (arg == "--population")
    {
      options.populationProvided = parsePositiveInt(value, options.population);
      if (!options.populationProvided) return reportInvalidValue(arg, value, "a positive integer");
    }
    else if (arg == "--trials")
    {
      options.trialsProvided = parsePositiveInt(value, options.trials);
      if (!options.trialsProvided) return reportInvalidValue(arg, value, "a positive integer");
    }
    else if (arg == "--mutation")
    {
      options.mutationProvided = parseProbability(value, options.mutation);
      if (!options.mutationProvided) return reportInvalidValue(arg, value, "a number from 0 to 1");
    }
    else if (arg == "--crossover")
    {
      options.crossoverProvided = parseProbability(value, options.crossover);
      if (!options.crossoverProvided) return reportInvalidValue(arg, value, "a number from 0 to 1");
    }
    else if (arg == "--grid")
    {
      options.gridProvided = parsePositiveInt(value, options.grid);
      if (!options.gridProvided) return reportInvalidValue(arg, value, "a positive integer");
    }
    else if (arg == "--tuning")
    {
      options.tuningProvided = parseInt(value, options.tuning) && options.tuning >= 0;
      if (!options.tuningProvided) return reportInvalidValue(arg, value, "a non-negative integer");
    }
    else if (arg == "--restarts")
    {
      options.restartsProvided = parsePositiveInt(value, options.restarts);
      if (!options.restartsProvided) return reportInvalidValue(arg, value, "a positive integer");
    }
    else if (arg == "--threads")
    {
      options.threadsProvided = parsePositiveInt(value, options.threads);
      if (!options.threadsProvided) return reportInvalidValue(arg, value, "a positive integer");
    }
    else if (arg == "--samples")
    {
      options.samplesProvided = parseInt(value, options.samples) && options.samples >= 0;
      if (!options.samplesProvided) return reportInvalidValue(arg, value, "a non-negative integer");
    }
    else if (arg == "--selection")
    {
      options.selectionProvided = true;
      if (value == "roulette") options.selection = Population::ParentSelectionMode::RouletteWheel;
      else if (value == "random") options.selection = Population::ParentSelectionMode::Random;
      else if (value == "tournament") options.selection = Population::ParentSelectionMode::Tournament;
      else return reportInvalidValue(arg, value, "roulette, random or tournament");
    }
    else if (arg == "--tournament")
    {
      options.tournamentProvided = parsePositiveInt(value, options.tournament);
      if (!options.tournamentProvided) return reportInvalidValue(arg, value, "a positive integer");
    }
    else if (arg == "--facilities")
    {
      options.facilitiesProvided = true;
      if (!parseInt(value, options.facilities) || options.facilities < 2 || options.facilities > 2048)
        return reportInvalidValue(arg, value, "an integer from 2 to 2048");
    }
    else if (arg == "--instance-seed")
    {
      options.instanceSeedProvided = true;
      if (!parseUnsigned(value, options.instanceSeed))
        return reportInvalidValue(arg, value, "an integer from 0 to 4294967295");
    }
    else if (arg == "--local-search")
    {
      options.localSearchProvided = true;
      if (!parseInt(value, options.localSearchBudget) || options.localSearchBudget < 0)
        return reportInvalidValue(arg, value, "a non-negative integer");
    }
    else if (arg == "--qap-target")
    {
      errno = 0;
      char* end = nullptr;
      options.qapTarget = std::strtoll(value.c_str(), &end, 10);
      options.qapTargetProvided = true;
      if (value.empty() || std::isspace(static_cast<unsigned char>(value[0])) || errno != 0 ||
          *end != '\0' || options.qapTarget < 0 || options.qapTarget > 9007199254740991LL)
        return reportInvalidValue(arg, value, "an integer from 0 to 9007199254740991");
    }
    else if (arg == "--data")
    {
      options.dataPath = value;
    }
    else if (arg == "--cv-se")
    {
      options.cvStandardErrorsProvided = parseNonNegativeDouble(value, options.cvStandardErrors);
      if (!options.cvStandardErrorsProvided) return reportInvalidValue(arg, value, "a non-negative number");
    }
    else if (arg == "--folds")
    {
      options.foldsProvided = parseInt(value, options.folds) && options.folds >= 0;
      if (!options.foldsProvided) return reportInvalidValue(arg, value, "a non-negative integer");
    }
    else if (arg == "--target")
    {
      options.targetColumn = value;
    }
    else if (arg == "--holdout")
    {
      options.holdoutProvided = parseProbability(value, options.holdout) && options.holdout < 1.0;
      if (!options.holdoutProvided) return reportInvalidValue(arg, value, "a number from 0 up to (not including) 1");
    }
    else if (arg == "--report-json")
    {
      options.reportJsonPath = value;
    }
    else if (arg == "--report-csv")
    {
      options.reportCsvPath = value;
    }
    else
    {
      return false;
    }
  }

  return options.mode.length() == 1;
}

Population::Settings applyOverrides(Population::Settings options, const CliOptions& cli)
{
  if (cli.seedProvided)
  {
    options.useFixedRandomSeed = true;
    options.randomSeed = cli.seed;
  }
  if (cli.populationProvided)
  {
    options.numberOfIndividuals = cli.population;
  }
  if (cli.trialsProvided)
  {
    options.numberOfTrials = cli.trials;
  }
  if (cli.mutationProvided)
  {
    options.bitMutationRate = cli.mutation;
  }
  if (cli.crossoverProvided)
  {
    options.crossOverRate = cli.crossover;
  }
  if (cli.selectionProvided)
  {
    options.parentSelection = cli.selection;
  }
  if (cli.samplesProvided)
  {
    options.reportSampleSize = cli.samples;
  }
  if (cli.tournamentProvided)
  {
    options.parentSelection = Population::ParentSelectionMode::Tournament;
    options.tournamentSize = cli.tournament;
  }
  return options;
}

bool shouldCaptureGenerations(const CliOptions& cli)
{
  return std::getenv("GAK_VERBOSE") != nullptr ||
         !cli.reportJsonPath.empty() ||
         !cli.reportCsvPath.empty();
}

int reportRun(Population& population, const Population::RunResult& result, const CliOptions& cli,
              const std::string& extraJsonResultMembers = std::string())
{
  const bool captureGenerationSummaries = shouldCaptureGenerations(cli);
  PopulationReporter::write(std::cout,
                            population,
                            result,
                            PopulationRunReportOptions(cli.showSettings, captureGenerationSummaries));

  if (!cli.reportJsonPath.empty())
  {
    std::ofstream jsonOut(cli.reportJsonPath.c_str());
    if (!jsonOut)
    {
      std::cerr << "Failed to open JSON report path: " << cli.reportJsonPath << '\n';
      return EXIT_FAILURE;
    }
    PopulationReporter::writeJson(jsonOut, population, result, extraJsonResultMembers);
  }

  if (!cli.reportCsvPath.empty())
  {
    std::ofstream csvOut(cli.reportCsvPath.c_str());
    if (!csvOut)
    {
      std::cerr << "Failed to open CSV report path: " << cli.reportCsvPath << '\n';
      return EXIT_FAILURE;
    }
    PopulationReporter::writeGenerationCsv(csvOut, population, result);
  }

  return EXIT_SUCCESS;
}

int runPopulation(Population& population, const CliOptions& cli)
{
  printGaParameters(population.settings());
  Population::RunResult result = population.execute(shouldCaptureGenerations(cli));
  return reportRun(population, result, cli);
}

// Seed for restart `index`: restart 0 keeps the base seed, so one restart
// reproduces a plain run exactly; later restarts get well-separated seeds.
unsigned int restartSeed(unsigned int baseSeed, int index)
{
  return baseSeed ^ (static_cast<unsigned int>(index) * 0x9E3779B9u);
}

// Run independent populations and report the one whose best formula has the
// lowest TRAINING fitness. Held-out rows never influence the choice, so the
// reported test score is still an honest estimate.
int runRegression(SymbolicRegression& regression, const Population::Settings& baseSettings,
                  const CliOptions& cli, int restarts)
{
  printGaParameters(baseSettings);
  printLabeledLine("restarts", restarts);
  std::cout << '\n';

  // Each restart gets its own copy of the problem (whose archive of the best
  // formula of each size is the only state evaluation changes) and its own
  // seeded population, so restarts can run on separate threads. Afterwards
  // the restarts are reported, compared and their archives merged in restart
  // order, which gives exactly the result of running them one by one.
  struct Restart
  {
    std::unique_ptr<SymbolicRegression> problem;
    std::unique_ptr<Population> population;
    Population::RunResult result;
    std::exception_ptr error;
  };
  const unsigned int baseSeed = baseSettings.useFixedRandomSeed ? baseSettings.randomSeed
                                                                : std::random_device{}();
  std::vector<Restart> runs(restarts);
  for (int index = 0 ; index < restarts ; index++)
  {
    Population::Settings settings = baseSettings;
    settings.useFixedRandomSeed = true;
    settings.randomSeed = restartSeed(baseSeed, index);
    runs[index].problem.reset(new SymbolicRegression(regression));
    runs[index].population.reset(new Population(settings, *runs[index].problem));
  }

  const bool capture = shouldCaptureGenerations(cli);
  std::atomic<int> next(0);
  auto work = [&]() {
    for (int index = next++ ; index < restarts ; index = next++)
    {
      try
      {
        runs[index].result = runs[index].population->execute(capture);
      }
      catch (...)
      {
        runs[index].error = std::current_exception();
      }
    }
  };
  const unsigned int cores = std::max(1u, std::thread::hardware_concurrency());
  const int threads = std::min(restarts, cli.threadsProvided ? cli.threads : static_cast<int>(cores));
  std::vector<std::thread> helpers;
  for (int helper = 1 ; helper < threads ; helper++) helpers.emplace_back(work);
  work();
  for (std::thread& helper : helpers) helper.join();
  for (const Restart& run : runs)
  {
    if (run.error) std::rethrow_exception(run.error);
  }

  Population* best = nullptr;
  Population::RunResult bestResult;
  double bestFitness = 0.0;
  for (int index = 0 ; index < restarts ; index++)
  {
    const Population::RunResult& result = runs[index].result;
    const double fitness = result.finalSummary.mostFit.front();
    if (restarts > 1)
    {
      std::cout << "Restart " << (index + 1) << " (seed " << runs[index].population->randomSeed()
                << "): fitness " << fitness << '\n';
    }
    if (!best || fitness < bestFitness)
    {
      best = runs[index].population.get();
      bestResult = result;
      bestFitness = fitness;
    }
    regression.mergeArchive(*runs[index].problem);
  }
  if (restarts > 1)
  {
    std::cout << "Best restart seed: " << best->randomSeed() << "\n\n";
  }

  // The GA's best formula minimizes TRAINING error, which on noisy data
  // rewards terms that fit the noise. The final answer is chosen instead from
  // the best formula of each size, by cross-validated error.
  std::vector<int> selectedGenes;
  SymbolicRegression::Fit selectedFit;
  std::string selectedJson;
  const bool selected = regression.selectByCrossValidation(selectedGenes, selectedFit);
  if (selected)
  {
    std::ostringstream json;
    json << "\"selected\": { \"archived_sizes\": " << regression.archivedSizeCount()
         << ", \"cv_folds\": " << regression.crossValidationFolds()
         << ", \"cv_r2\": " << selectedFit.crossValidatedR2
         << ", \"cv_rmse\": " << selectedFit.crossValidatedRmse
         << ", \"visualization\": ";
    regression.writeVisualizationJson(regression.genesFromValues(selectedGenes), json);
    json << " }";
    selectedJson = json.str();
  }
  const int status = reportRun(*best, bestResult, cli, selectedJson);
  if (selected)
  {
    std::cout << "\nSelected by " << regression.crossValidationFolds()
              << "-fold cross-validation (from the best formula of each of "
              << regression.archivedSizeCount() << " sizes; cv R2="
              << std::fixed << std::setprecision(4) << selectedFit.crossValidatedR2
              << " RMSE=" << selectedFit.crossValidatedRmse << std::defaultfloat << "):\n";
    regression.printCandidate(regression.genesFromValues(selectedGenes), std::cout);
    std::cout << std::fixed << std::setprecision(6) << selectedFit.fitness << std::defaultfloat << '\n';
  }
  return status;
}
}

int runGa(int argc, char *argv[])
{
  CliOptions cli;
  if (!parseCliOptions(argc, argv, cli))
  {
    // Asking for help is not an error: usage goes to stdout with status 0.
    usage(cli.helpRequested ? std::cout : std::cerr);
    return cli.helpRequested ? EXIT_SUCCESS : EXIT_FAILURE;
  }

  if ((cli.localSearchProvided || cli.qapTargetProvided || cli.facilitiesProvided || cli.instanceSeedProvided) &&
      cli.mode != "P" && cli.mode != "p")
  {
    std::cerr << "QAP options apply only to mode P\n";
    return EXIT_FAILURE;
  }
  if (cli.noRotation && cli.mode != "B" && cli.mode != "b")
  {
    std::cerr << "--no-rotation applies only to mode B\n";
    return EXIT_FAILURE;
  }

  switch (cli.mode[0])
  {
    case 'd':
    case 'D':
      {
        printDomeInput();
        Dome dome;
        Population population(applyOverrides(make_dome_options(), cli), dome);
        return runPopulation(population, cli);
      }
    case '6':
      {
        printF6Input();
        F6 f6;
        Population population(applyOverrides(make_f6_options(), cli), f6);
        return runPopulation(population, cli);
      }
    case 'A':
    case 'a':
      {
        printAlphaInput();
        Population::Settings settings = applyOverrides(make_alpha_options(), cli);
        Alpha alpha(settings);
        Population population(settings, alpha);
        return runPopulation(population, cli);
      }
    case 'S':
    case 's':
      {
        printSpellInput();
        Spell spell;
        Population population(applyOverrides(make_spell_options(), cli), spell);
        return runPopulation(population, cli);
      }
    case 'T':
    case 't':
      {
        const int gridSize = cli.gridProvided ? cli.grid : 500;
        Population::Settings settings = applyOverrides(make_traveling_salesman_options(), cli);
        TravelingSalesman travelingSalesman(settings, gridSize);
        Population population(settings, travelingSalesman);
        travelingSalesman.writeCityList(std::cout);
        return runPopulation(population, cli);
      }
    case 'Q':
    case 'q':
      {
        printNQueensInput();
        NQueens queens;
        Population population(applyOverrides(make_nqueens_options(), cli), queens);
        return runPopulation(population, cli);
      }
    case 'P':
    case 'p':
      {
        std::unique_ptr<QuadraticAssignment> qap;
        if (cli.dataPath.empty())
          qap = std::make_unique<QuadraticAssignment>(QuadraticAssignment::gridInstance(
             cli.facilities, cli.instanceSeed, cli.localSearchBudget, cli.qapTarget));
        else
        {
          if (cli.facilitiesProvided || cli.instanceSeedProvided)
            throw GAFatalException(__FILE__, __LINE__, "--facilities and --instance-seed cannot be combined with --data");
          std::ifstream input(cli.dataPath);
          if (!input) throw GAFatalException(__FILE__, __LINE__, "Cannot open QAP data file: " + cli.dataPath);
          qap = std::make_unique<QuadraticAssignment>(QuadraticAssignment::read(input, cli.localSearchBudget,
                                                                                cli.qapTarget));
        }
        qap->writeInput(std::cout);
        if (cli.dataPath.empty()) std::cout << "  instance seed     : " << cli.instanceSeed << "\n\n";
        Population population(applyOverrides(qap->recommendedSettings(), cli), *qap);
        printGaParameters(population.settings());
        const auto result = population.execute(shouldCaptureGenerations(cli));
        // Costs are exact integers (the problem bounds them below 2^53), so
        // print them as integers rather than in double's default format.
        const long long bestCost = static_cast<long long>(result.finalSummary.mostFit.front());
        std::cout << "QAP result:\n  best cost         : " << bestCost
                  << "\n  stop reason       : " << (result.solutionFound ? "target reached" :
                       result.stalled ? "no new candidates accepted" : "evaluation budget exhausted");
        if (qap->knownOptimum() >= 0)
          std::cout << "\n  proven optimum    : " << qap->knownOptimum()
                    << "\n  gap to optimum    : " << std::fixed << std::setprecision(2)
                    << 100.0 * static_cast<double>(bestCost - qap->knownOptimum()) / qap->knownOptimum()
                    << "%" << std::defaultfloat << std::setprecision(6);
        std::cout << "\n\n";
        std::cout << "QAP search work:\n  fitness calls     : " << qap->fitnessCalls()
                  << "\n  local swap probes : " << qap->localSearchProbes() << "\n\n";
        std::ostringstream extra;
        extra << "\"qap_search\": { \"local_search_budget\": " << qap->localSearchBudget()
              << ", \"instance_seed\": ";
        if (cli.dataPath.empty()) extra << cli.instanceSeed; else extra << "null";
        extra << ", \"known_optimum\": ";
        if (qap->knownOptimum() >= 0) extra << qap->knownOptimum(); else extra << "null";
        extra
              << ", \"local_swap_probes\": " << qap->localSearchProbes()
              << ", \"fitness_calls\": " << qap->fitnessCalls() << " }, \"qap_instance\": ";
        qap->writeInstanceJson(extra);
        return reportRun(population, result, cli, extra.str());
      }
    case 'B':
    case 'b':
      {
        std::unique_ptr<BinPacking> problem;
        if (cli.dataPath.empty())
        {
          problem.reset(new BinPacking(!cli.noRotation));
        }
        else
        {
          std::ifstream input(cli.dataPath);
          if (!input) throw GAFatalException(__FILE__, __LINE__, "Cannot open parts file: " + cli.dataPath);
          problem.reset(new BinPacking(BinPacking::read(input, cli.dataPath, !cli.noRotation)));
        }
        BinPacking& packing = *problem;
        packing.writeInput(std::cout);
        Population population(applyOverrides(packing.recommendedSettings(), cli), packing);
        return runPopulation(population, cli);
      }
    case 'K':
    case 'k':
      {
        printKnapsackInput();
        Knapsack knapsack;
        Population population(applyOverrides(make_knapsack_options(), cli), knapsack);
        return runPopulation(population, cli);
      }
    case 'L':
    case 'l':
      {
        printLatinSquareInput();
        LatinSquare latinSquare;
        Population population(applyOverrides(make_latin_square_options(), cli), latinSquare);
        return runPopulation(population, cli);
      }
    case 'G':
    case 'g':
      {
        printGraphColoringInput();
        GraphColoring graphColoring;
        Population population(applyOverrides(make_graph_coloring_options(), cli), graphColoring);
        return runPopulation(population, cli);
      }
    case 'M':
    case 'm':
      {
        printTimetableInput();
        Timetable timetable;
        Population population(applyOverrides(make_timetable_options(), cli), timetable);
        return runPopulation(population, cli);
      }
    case 'U':
    case 'u':
      {
        printSudokuPuzzle();
        Sudoku sudoku;
        Population population(applyOverrides(make_sudoku_options(), cli), sudoku);
        return runPopulation(population, cli);
      }
    case 'C':
    case 'c':
      {
        printSudokuPuzzle();
        Population::Settings settings = applyOverrides(make_constrained_sudoku_options(), cli);
        SudokuConstrained sudoku(settings);
        Population population(settings, sudoku);
        return runPopulation(population, cli);
      }
    case 'R':
    case 'r':
      {
        if (cli.dataPath.empty())
        {
          std::cerr << "Mode R needs --data PATH (a CSV with a header row)\n";
          return EXIT_FAILURE;
        }
        SymbolicRegression::Config config;
        if (cli.holdoutProvided)
        {
          config.holdoutFraction = cli.holdout;
        }
        if (cli.tuningProvided)
        {
          config.constantTuningBudget = cli.tuning;
        }
        if (cli.foldsProvided)
        {
          config.crossValidationFolds = cli.folds;
        }
        if (cli.cvStandardErrorsProvided)
        {
          config.selectionStandardErrors = cli.cvStandardErrors;
        }
        SymbolicRegression regression(loadCsvDataset(cli.dataPath, cli.targetColumn), config);
        printRegressionInput(regression);
        return runRegression(regression,
                             applyOverrides(make_regression_options(regression.alphabetSize(),
                                                                    regression.dataset().inputCount()), cli),
                             cli, cli.restartsProvided ? cli.restarts : kDefaultRegressionRestarts);
      }
    default:
      usage(std::cerr);
      return EXIT_FAILURE;
  }
}

int main(int argc, char *argv[])
{
  // Configuration problems (for example a population too small for the
  // deletion mode) surface as GAFatalException; report them cleanly instead
  // of terminating with an uncaught exception.
  try
  {
    return runGa(argc, argv);
  }
  catch (const std::exception& error)
  {
    std::cerr << "GA: " << error.what() << '\n';
    return EXIT_FAILURE;
  }
}
