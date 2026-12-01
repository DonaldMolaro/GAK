#include "qap.hh"

#include <algorithm>
#include <cstdlib>
#include <istream>
#include <numeric>
#include <ostream>
#include <string>
#include <utility>

#include "chromosome.hh"
#include "except.hh"
#include "random.hh"

namespace
{
constexpr long long kMaxExactCost = 9007199254740991LL;

QuadraticAssignment::Matrix demoFlow()
{
   return {{0, 9, 1, 0, 2, 0, 0, 4}, {9, 0, 7, 1, 0, 3, 0, 0}, {1, 7, 0, 8, 0, 0, 2, 0},
           {0, 1, 8, 0, 5, 0, 0, 2}, {2, 0, 0, 5, 0, 9, 1, 0}, {0, 3, 0, 0, 9, 0, 6, 1},
           {0, 0, 2, 0, 1, 6, 0, 8}, {4, 0, 0, 2, 0, 1, 8, 0}};
}

QuadraticAssignment::Matrix demoDistance()
{
   QuadraticAssignment::Matrix distances(8, std::vector<long long>(8));
   for (int i = 0; i < 8; ++i)
   {
      for (int j = 0; j < 8; ++j)
      {
         distances[i][j] = std::abs(i % 4 - j % 4) + std::abs(i / 4 - j / 4);
      }
   }
   return distances;
}
} // namespace

QuadraticAssignment::QuadraticAssignment(int localSearchBudget, long long targetCost)
   : QuadraticAssignment(demoFlow(), demoDistance(), localSearchBudget, targetCost)
{
   knownOptimum_ = 180;
   for (int i = 0; i < 8; ++i)
   {
      locations_.push_back({i % 4, i / 4});
   }
   // The built-in eight-facility instance has optimum 180, independently
   // verified over all 8! assignments in the tests. It is not a QAPLIB instance.
}

QuadraticAssignment QuadraticAssignment::gridInstance(int facilities, unsigned int seed, int budget,
                                                      long long target)
{
   if (facilities < 2 || facilities > 2048)
   {
      throw GAFatalException(__FILE__, __LINE__, "QAP facility count must be from 2 to 2048");
   }
   if (target < -1)
   {
      throw GAFatalException(__FILE__, __LINE__, "QAP target cost must be nonnegative (or -1 for none)");
   }
   int columns = 1;
   while (columns * columns < facilities)
   {
      ++columns;
   }
   Matrix flow(facilities, std::vector<long long>(facilities));
   Matrix distance = flow;
   std::vector<int> facilityAtLocation(facilities);
   std::iota(facilityAtLocation.begin(), facilityAtLocation.end(), 0);
   std::mt19937 generator(seed);
   gak::shuffle(facilityAtLocation.begin(), facilityAtLocation.end(), generator);
   long long optimum = 0;
   for (int location = 0; location < facilities; ++location)
   {
      for (int next : {location + 1, location + columns})
      {
         if (next >= facilities || (next == location + 1 && location / columns != next / columns))
         {
            continue;
         }
         const int a = facilityAtLocation[location], b = facilityAtLocation[next];
         const long long weight = gak::uniformInt(generator, 5, 25);
         flow[a][b] = flow[b][a] = weight;
         optimum += 2 * weight;
      }
      for (int other = 0; other < facilities; ++other)
      {
         distance[location][other] =
            std::abs(location % columns - other % columns) + std::abs(location / columns - other / columns);
      }
   }
   QuadraticAssignment problem(std::move(flow), std::move(distance), budget, target < 0 ? optimum : target);
   problem.knownOptimum_ = optimum;
   for (int i = 0; i < facilities; ++i)
   {
      problem.locations_.push_back({i % columns, i / columns});
   }
   return problem;
}

QuadraticAssignment::QuadraticAssignment(Matrix flow, Matrix distance, int localSearchBudget,
                                         long long targetCost)
   : flow_(std::move(flow)), distance_(std::move(distance)), localSearchBudget_(localSearchBudget),
     targetCost_(targetCost)
{
   if (size() < 2 || size() > 2048 || distance_.size() != flow_.size() || localSearchBudget < 0 ||
       targetCost < -1 || targetCost > kMaxExactCost)
   {
      throw GAFatalException(
         __FILE__, __LINE__,
         "QAP needs 2..2048 facilities, matching matrices, and nonnegative search budgets/targets");
   }
   long long maxFlow = 0, maxDistance = 0;
   for (int i = 0; i < size(); ++i)
   {
      if (flow_[i].size() != flow_.size() || distance_[i].size() != flow_.size())
      {
         throw GAFatalException(__FILE__, __LINE__, "QAP matrices must be square and have the same size");
      }
      for (int j = 0; j < size(); ++j)
      {
         if (flow_[i][j] < 0 || distance_[i][j] < 0)
         {
            throw GAFatalException(__FILE__, __LINE__, "QAP matrix entries must be nonnegative integers");
         }
         maxFlow = std::max(maxFlow, flow_[i][j]);
         maxDistance = std::max(maxDistance, distance_[i][j]);
      }
   }
   // Conservatively bound every objective, so both integer delta arithmetic
   // and conversion to the engine's double fitness remain exact.
   if (static_cast<long double>(maxFlow) * maxDistance * size() * size() > kMaxExactCost)
   {
      throw GAFatalException(__FILE__, __LINE__,
                             "QAP costs exceed the exact integer range supported by double fitness");
   }
}

QuadraticAssignment QuadraticAssignment::read(std::istream& input, int budget, long long target)
{
   int n = 0;
   if (!(input >> n) || n < 2 || n > 2048)
   {
      throw GAFatalException(__FILE__, __LINE__, "QAP file must start with a size from 2 to 2048");
   }
   Matrix flow(n, std::vector<long long>(n)), distance = flow;
   for (Matrix* matrix : {&flow, &distance})
   {
      for (auto& row : *matrix)
      {
         for (auto& entry : row)
         {
            if (!(input >> entry))
            {
               throw GAFatalException(__FILE__, __LINE__, "QAP file needs two complete integer matrices");
            }
         }
      }
   }
   input >> std::ws;
   if (!input.eof())
   {
      throw GAFatalException(__FILE__, __LINE__, "QAP file contains unexpected trailing data");
   }
   return QuadraticAssignment(std::move(flow), std::move(distance), budget, target);
}

Population::Settings QuadraticAssignment::recommendedSettings() const
{
   Population::Settings settings;
   settings.operation = Population::OperationMode::Minimize;
   settings.chromosomeLength = size();
   settings.baseStates = size();
   settings.numberOfIndividuals = size() <= 8 ? 100 : 200;
   settings.numberOfTrials = size() <= 8 ? 10000 : 100000;
   settings.bitMutationRate = 0.04;
   settings.crossOverRate = 0.8;
   settings.parentSelection = Population::ParentSelectionMode::Tournament;
   settings.deletion = Population::DeletionMode::DeleteHalf;
   settings.fitness = Population::FitnessMode::LinearNormalized;
   return settings;
}

void QuadraticAssignment::validatePopulation(const Population& population) const
{
   const auto& settings = population.settings();
   if (settings.operation != Population::OperationMode::Minimize || settings.chromosomeLength != size() ||
       settings.baseStates != size() || settings.variableLength != Population::VariableLengthMode::Fixed)
   {
      throw GAFatalException(__FILE__, __LINE__,
                             "QAP requires minimization and a fixed permutation with one state per facility");
   }
}

void QuadraticAssignment::validateGenes(const BaseString& genes) const
{
   if (genes.length() != size() || genes.states() != size())
   {
      throw GAFatalException(__FILE__, __LINE__, "QAP candidate has the wrong length or alphabet");
   }
   std::vector<bool> used(size(), false);
   for (int i = 0; i < size(); ++i)
   {
      const int location = genes.valueAt(i);
      if (location < 0 || location >= size() || used[location])
      {
         throw GAFatalException(__FILE__, __LINE__, "QAP candidate must assign each location exactly once");
      }
      used[location] = true;
   }
}

long long QuadraticAssignment::cost(const BaseString& genes) const
{
   validateGenes(genes);
   long long value = 0;
   for (int i = 0; i < size(); ++i)
   {
      for (int j = 0; j < size(); ++j)
      {
         value += flow_[i][j] * distance_[genes.valueAt(i)][genes.valueAt(j)];
      }
   }
   return value;
}

double QuadraticAssignment::evaluateFitness(const BaseString& genes)
{
   ++fitnessCalls_;
   return static_cast<double>(cost(genes));
}

bool QuadraticAssignment::hasReachedSolution(const Population&, const BaseString& genes, double) const
{
   return targetCost_ >= 0 && cost(genes) <= targetCost_;
}

std::unique_ptr<Chromosome> QuadraticAssignment::initializeCandidate(Population& population)
{
   std::vector<int> order(size());
   std::iota(order.begin(), order.end(), 0);
   gak::shuffle(order.begin(), order.end(), population.randomEngine());
   BaseString genes(size(), size());
   for (int i = 0; i < size(); ++i)
   {
      genes.setValue(i, order[i]);
   }
   return std::make_unique<Chromosome>(std::move(genes), false, size());
}

BaseString QuadraticAssignment::orderCrossover(const BaseString& first, const BaseString& second, int start,
                                               int end) const
{
   BaseString child(size(), size());
   std::vector<bool> used(size(), false);
   for (int i = start; i < end; ++i)
   {
      child.setValue(i, first.valueAt(i));
      used[first.valueAt(i)] = true;
   }
   int write = end % size();
   for (int i = 0; i < size(); ++i)
   {
      const int value = second.valueAt((end + i) % size());
      if (used[value])
      {
         continue;
      }
      child.setValue(write, value);
      used[value] = true;
      write = (write + 1) % size();
   }
   return child;
}

std::pair<std::unique_ptr<Chromosome>, std::unique_ptr<Chromosome>>
QuadraticAssignment::mateCandidates(Population& population, Chromosome& mother, Chromosome& father)
{
   validateGenes(mother.genes());
   validateGenes(father.genes());
   if (!gak::chance(population.randomEngine(), population.settings().crossOverRate))
   {
      return {std::make_unique<Chromosome>(mother.genes(), false, size()),
              std::make_unique<Chromosome>(father.genes(), false, size())};
   }
   int start = gak::uniformIndex(population.randomEngine(), size());
   int end = gak::uniformIndex(population.randomEngine(), size());
   if (start > end)
   {
      std::swap(start, end);
   }
   ++end;
   return {
      std::make_unique<Chromosome>(orderCrossover(mother.genes(), father.genes(), start, end), false, size()),
      std::make_unique<Chromosome>(orderCrossover(father.genes(), mother.genes(), start, end), false,
                                   size())};
}

long long QuadraticAssignment::uncheckedSwapDelta(const BaseString& genes, int a, int b) const
{
   if (a == b)
   {
      return 0;
   }
   const int x = genes.valueAt(a), y = genes.valueAt(b);
   long long delta = (flow_[a][a] - flow_[b][b]) * (distance_[y][y] - distance_[x][x]) +
                     (flow_[a][b] - flow_[b][a]) * (distance_[y][x] - distance_[x][y]);
   for (int k = 0; k < size(); ++k)
   {
      if (k == a || k == b)
      {
         continue;
      }
      const int z = genes.valueAt(k);
      delta += flow_[a][k] * (distance_[y][z] - distance_[x][z]) +
               flow_[b][k] * (distance_[x][z] - distance_[y][z]) +
               flow_[k][a] * (distance_[z][y] - distance_[z][x]) +
               flow_[k][b] * (distance_[z][x] - distance_[z][y]);
   }
   return delta;
}

long long QuadraticAssignment::swapDelta(const BaseString& genes, int a, int b) const
{
   validateGenes(genes);
   if (a < 0 || b < 0 || a >= size() || b >= size())
   {
      throw GAFatalException(__FILE__, __LINE__, "QAP swap indices are out of range");
   }
   return uncheckedSwapDelta(genes, a, b);
}

int QuadraticAssignment::improve(BaseString& genes, int probeBudget)
{
   validateGenes(genes);
   if (probeBudget < 0)
   {
      throw GAFatalException(__FILE__, __LINE__, "QAP local search budget must be nonnegative");
   }
   int probes = 0;
   bool changed = true;
   while (changed && probes < probeBudget)
   {
      changed = false;
      for (int a = 0; a < size() - 1 && !changed && probes < probeBudget; ++a)
      {
         for (int b = a + 1; b < size() && probes < probeBudget; ++b)
         {
            ++probes;
            if (uncheckedSwapDelta(genes, a, b) < 0)
            {
               genes.swapValues(a, b);
               changed = true;
               break;
            }
         }
      }
   }
   localSearchProbes_ += static_cast<std::uint64_t>(probes);
   return probes;
}

void QuadraticAssignment::mutateCandidate(Population& population, Chromosome& chromosome)
{
   validateGenes(chromosome.genes());
   for (int i = 0; i < size(); ++i)
   {
      if (gak::chance(population.randomEngine(), population.settings().bitMutationRate))
      {
         int other = gak::uniformIndex(population.randomEngine(), size() - 1);
         if (other >= i)
         {
            ++other;
         }
         chromosome.genes().swapValues(i, other);
      }
   }
   if (localSearchBudget_ > 0)
   {
      improve(chromosome.genes(), localSearchBudget_);
   }
}

void QuadraticAssignment::printCandidate(const BaseString& genes, std::ostream& out) const
{
   validateGenes(genes);
   out << "Assignment (facility->location):";
   for (int i = 0; i < size(); ++i)
   {
      out << ' ' << i + 1 << "->" << genes.valueAt(i) + 1;
   }
   out << " ::";
}

void QuadraticAssignment::writeInput(std::ostream& out) const
{
   out << "Problem input:\n  problem           : quadratic assignment\n  facilities        : " << size()
       << "\n  objective         : sum flow[i][j] * distance[p[i]][p[j]] (all ordered pairs)"
       << "\n  local search      : " << localSearchBudget_ << " swap probes per child"
       << "\n  target cost       : ";
   if (targetCost_ < 0)
   {
      out << "none (budget-limited search)";
   }
   else
   {
      out << targetCost_ << " (reference threshold)";
   }
   if (knownOptimum_ >= 0)
   {
      out << "\n  proven optimum    : " << knownOptimum_;
   }
   out << "\n  matrix order      : flow, then distance\n";
   for (const Matrix* matrix : {&flow_, &distance_})
   {
      if (size() > 16)
      {
         out << "  matrix display    : omitted above 16 facilities\n";
         break;
      }
      out << (matrix == &flow_ ? "  flow:\n" : "  distance:\n");
      std::size_t width = 2;
      for (const auto& row : *matrix)
      {
         for (long long entry : row)
         {
            width = std::max(width, std::to_string(entry).size() + 1);
         }
      }
      for (const auto& row : *matrix)
      {
         out << "    ";
         for (long long entry : row)
         {
            out << std::string(width - std::to_string(entry).size(), ' ') << entry;
         }
         out << '\n';
      }
   }
   out << '\n';
}

void QuadraticAssignment::writeVisualizationJson(const BaseString& genes, std::ostream& out) const
{
   const long long value = cost(genes);
   out << "{ \"type\": \"quadratic_assignment\", \"cost\": " << value << ", \"target_cost\": ";
   if (targetCost_ < 0)
   {
      out << "null";
   }
   else
   {
      out << targetCost_;
   }
   out << ", \"known_optimum\": ";
   if (knownOptimum_ < 0)
   {
      out << "null";
   }
   else
   {
      out << knownOptimum_;
   }
   out << ", \"assignment\": [";
   for (int i = 0; i < size(); ++i)
   {
      if (i)
      {
         out << ',';
      }
      out << genes.valueAt(i);
   }
   out << "] }";
}

void QuadraticAssignment::writeInstanceJson(std::ostream& out) const
{
   out << "{ \"location_coordinates\": [";
   for (std::size_t i = 0; i < locations_.size(); ++i)
   {
      if (i)
      {
         out << ',';
      }
      out << "{\"x\":" << locations_[i].first << ",\"y\":" << locations_[i].second << '}';
   }
   out << "], \"flow\": [";
   for (int i = 0; i < size(); ++i)
   {
      if (i)
      {
         out << ',';
      }
      out << '[';
      for (int j = 0; j < size(); ++j)
      {
         if (j)
         {
            out << ',';
         }
         out << flow_[i][j];
      }
      out << ']';
   }
   out << "], \"distance\": [";
   for (int i = 0; i < size(); ++i)
   {
      if (i)
      {
         out << ',';
      }
      out << '[';
      for (int j = 0; j < size(); ++j)
      {
         if (j)
         {
            out << ',';
         }
         out << distance_[i][j];
      }
      out << ']';
   }
   out << "] }";
}
