#pragma once

#include <cstdint>
#include <iosfwd>
#include <memory>
#include <utility>
#include <vector>

#include "base.hh"
#include "population.hh"

class QuadraticAssignment : public PopulationProblem
{
public:
   using Matrix = std::vector<std::vector<long long>>;
   explicit QuadraticAssignment(int localSearchBudget = 0, long long targetCost = 180);
   // A shuffled grid-flow instance with a provable optimum: every positive
   // flow can simultaneously be placed at the minimum nonzero distance (1).
   static QuadraticAssignment gridInstance(int facilities, unsigned int instanceSeed,
                                           int localSearchBudget = 0, long long targetCost = -1);
   QuadraticAssignment(Matrix flow, Matrix distance, int localSearchBudget = 0, long long targetCost = -1);
   // QAPLIB whitespace format: n, then n*n flow entries, then n*n distances.
   static QuadraticAssignment read(std::istream& input, int localSearchBudget = 0, long long targetCost = -1);
   Population::Settings recommendedSettings() const;
   void validatePopulation(const Population& population) const override;
   double evaluateFitness(const BaseString& genes) override;
   bool hasReachedSolution(const Population&, const BaseString& genes, double) const override;
   std::unique_ptr<Chromosome> initializeCandidate(Population& population) override;
   std::pair<std::unique_ptr<Chromosome>, std::unique_ptr<Chromosome>>
   mateCandidates(Population& population, Chromosome& mother, Chromosome& father) override;
   void mutateCandidate(Population& population, Chromosome& chromosome) override;
   void printCandidate(const BaseString& genes, std::ostream& out) const override;
   // One frame: the assignment and its cost. The matrices do not change
   // during a run, so they are written once, by writeInstanceJson.
   void writeVisualizationJson(const BaseString& genes, std::ostream& out) const override;
   // The fixed instance data: location coordinates (empty for loaded files)
   // and the flow and distance matrices.
   void writeInstanceJson(std::ostream& out) const;
   void writeInput(std::ostream& out) const;

   long long cost(const BaseString& genes) const;
   long long swapDelta(const BaseString& genes, int first, int second) const;
   int improve(BaseString& genes, int probeBudget);
   int size() const { return static_cast<int>(flow_.size()); }
   int localSearchBudget() const { return localSearchBudget_; }
   std::uint64_t localSearchProbes() const { return localSearchProbes_; }
   std::uint64_t fitnessCalls() const { return fitnessCalls_; }
   long long knownOptimum() const { return knownOptimum_; }

private:
   void validateGenes(const BaseString& genes) const;
   long long uncheckedSwapDelta(const BaseString& genes, int a, int b) const;
   BaseString orderCrossover(const BaseString& first, const BaseString& second, int start, int end) const;
   Matrix flow_;
   Matrix distance_;
   int localSearchBudget_;
   long long targetCost_;
   long long knownOptimum_ = -1;
   std::vector<std::pair<int, int>> locations_;
   std::uint64_t localSearchProbes_ = 0;
   std::uint64_t fitnessCalls_ = 0;
};
