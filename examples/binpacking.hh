#pragma once

#include <iosfwd>
#include <string>
#include <vector>

#include "population.hh"

// Random keys determine part order; a guillotine decoder constructs a legal
// packing, so generic crossover and mutation never duplicate or lose parts.
class BinPacking : public PopulationProblem
{
public:
   struct Part
   {
      int width;
      int height;
   };
   struct Placement
   {
      int part;
      int sheet;
      int x;
      int y;
      int width;
      int height;
      bool rotated;
   };
   struct Layout
   {
      std::vector<Placement> placements;
      std::vector<long long> usedArea;
   };

   static constexpr int kGeneStates = 256;
   BinPacking();
   BinPacking(int sheetWidth, int sheetHeight, std::vector<Part> parts, bool allowRotation = true);
   // The built-in instance, with rotation optionally disabled.
   explicit BinPacking(bool allowRotation);
   // A parts file: a "sheet WIDTH HEIGHT" line, then one "WIDTH HEIGHT
   // [COUNT]" line per part type. Blank lines and text after '#' are ignored.
   static BinPacking read(std::istream& input, const std::string& source, bool allowRotation = true);

   Population::Settings recommendedSettings() const;
   void validatePopulation(const Population& population) const override;
   double evaluateFitness(const BaseString& genes) override;
   bool hasReachedSolution(const Population&, const BaseString& genes, double) const override;
   void printCandidate(const BaseString& genes, std::ostream& out) const override;
   void writeVisualizationJson(const BaseString& genes, std::ostream& out) const override;
   void writeInput(std::ostream& out) const;

   Layout decode(const BaseString& genes) const;
   int sheetWidth() const { return sheetWidth_; }
   int sheetHeight() const { return sheetHeight_; }
   int areaLowerBound() const;
   long long totalArea() const { return totalArea_; }
   const std::vector<Part>& parts() const { return parts_; }

private:
   int sheetWidth_;
   int sheetHeight_;
   std::vector<Part> parts_;
   bool allowRotation_;
   long long totalArea_ = 0;
};
