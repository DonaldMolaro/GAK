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
