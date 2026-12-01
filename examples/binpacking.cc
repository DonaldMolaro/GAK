#include "binpacking.hh"

#include <algorithm>
#include <iomanip>
#include <istream>
#include <limits>
#include <numeric>
#include <ostream>
#include <sstream>
#include <string>
#include <utility>

#include "base.hh"
#include "except.hh"

constexpr int BinPacking::kGeneStates;

namespace
{
// 22 parts cut from three 20 x 20 sheets by straight end-to-end cuts, with
// two small pieces then removed: 1137 of 1200 units, a 95% fill. Three
// sheets are achievable but rarely reached by chance: in a 10-seed check
// no random initial population held a three-sheet layout, and the GA found
// one in every run, after about 20 generations. (data/packing_small.parts
// is the easier 12-part demo it replaced, solved in generation 0.)
std::vector<BinPacking::Part> builtInParts()
{
   return {{18, 9}, {20, 8}, {10, 14}, {8, 14}, {20, 5}, {20, 3}, {14, 4}, {20, 2}, {20, 2}, {20, 2}, {18, 2},
           {17, 2}, {15, 2}, {2, 14},  {12, 2}, {2, 9},  {3, 6},  {3, 5},  {5, 2},  {2, 3},  {2, 2},  {2, 2}};
}
} // namespace

BinPacking::BinPacking() : BinPacking(true)
{
}

BinPacking::BinPacking(bool allowRotation) : BinPacking(20, 20, builtInParts(), allowRotation)
{
}

BinPacking::BinPacking(int sheetWidth, int sheetHeight, std::vector<Part> parts, bool allowRotation)
   : sheetWidth_(sheetWidth), sheetHeight_(sheetHeight), parts_(std::move(parts)),
     allowRotation_(allowRotation)
{
   // Two genes per part must fit the engine's 2048-gene safety limit.
   if (sheetWidth <= 0 || sheetHeight <= 0 || parts_.empty() || parts_.size() > 1024)
   {
      throw GAFatalException(__FILE__, __LINE__,
                             "BinPacking needs positive sheet dimensions and 1..1024 parts");
   }

   const long long sheetArea = static_cast<long long>(sheetWidth_) * sheetHeight_;
   if (sheetArea > std::numeric_limits<long long>::max() / static_cast<long long>(parts_.size()))
   {
      throw GAFatalException(__FILE__, __LINE__, "BinPacking total sheet area exceeds the supported range");
   }

   for (const Part& part : parts_)
   {
      const bool fits = part.width <= sheetWidth_ && part.height <= sheetHeight_;
      const bool fitsRotated = allowRotation_ && part.height <= sheetWidth_ && part.width <= sheetHeight_;
      if (part.width <= 0 || part.height <= 0 || (!fits && !fitsRotated))
      {
         throw GAFatalException(__FILE__, __LINE__,
                                "BinPacking part must have positive dimensions and fit on a sheet");
      }
      totalArea_ += static_cast<long long>(part.width) * part.height;
   }
}

BinPacking BinPacking::read(std::istream& input, const std::string& source, bool allowRotation)
{
   auto fail = [&source](int line, const std::string& reason)
   {
      std::ostringstream message;
      message << source << ':' << line << ": " << reason;
      throw GAFatalException(__FILE__, __LINE__, message.str());
   };
   int sheetWidth = 0;
   int sheetHeight = 0;
   bool haveSheet = false;
   std::vector<Part> parts;
   std::string text;
   int lineNumber = 0;
   while (std::getline(input, text))
   {
      ++lineNumber;
      const std::size_t comment = text.find('#');
      if (comment != std::string::npos)
      {
         text.erase(comment);
      }
      std::istringstream line(text);
      std::string first;
      if (!(line >> first))
      {
         continue;
      }
      std::string trailing;
      if (!haveSheet)
      {
         if (first != "sheet" || !(line >> sheetWidth >> sheetHeight) || (line >> trailing))
         {
            fail(lineNumber, "expected 'sheet WIDTH HEIGHT' first");
         }
         haveSheet = true;
         continue;
      }
      std::istringstream values(text);
      int width = 0;
      int height = 0;
      int count = 1;
      if (!(values >> width >> height))
      {
         fail(lineNumber, "expected 'WIDTH HEIGHT [COUNT]'");
      }
      if (!(values >> count))
      {
         values.clear();
         count = 1;
      }
      else if (count <= 0)
      {
         fail(lineNumber, "count must be positive");
      }
      if (values >> trailing)
      {
         fail(lineNumber, "unexpected text after 'WIDTH HEIGHT [COUNT]'");
      }
      if (parts.size() + static_cast<std::size_t>(count) > 1024)
      {
         fail(lineNumber, "more than 1024 parts");
      }
      parts.insert(parts.end(), static_cast<std::size_t>(count), Part{width, height});
   }
   if (!haveSheet)
   {
      fail(lineNumber, "no 'sheet WIDTH HEIGHT' line");
   }
   if (parts.empty())
   {
      fail(lineNumber, "no parts listed");
   }
   return BinPacking(sheetWidth, sheetHeight, std::move(parts), allowRotation);
}

Population::Settings BinPacking::recommendedSettings() const
{
   Population::Settings settings;
   settings.operation = Population::OperationMode::Minimize;
   settings.numberOfIndividuals = 100;
   settings.numberOfTrials = 12000;
   settings.chromosomeLength = static_cast<int>(parts_.size()) * 2;
   settings.baseStates = kGeneStates;
   settings.bitMutationRate = 0.04;
   settings.crossOverRate = 0.75;
   settings.parentSelection = Population::ParentSelectionMode::Tournament;
   settings.deletion = Population::DeletionMode::DeleteHalf;
   settings.fitness = Population::FitnessMode::LinearNormalized;
   return settings;
}

void BinPacking::validatePopulation(const Population& population) const
{
   const auto& settings = population.settings();
   if (settings.chromosomeLength != static_cast<int>(parts_.size()) * 2 ||
       settings.baseStates != kGeneStates ||
       settings.variableLength != Population::VariableLengthMode::Fixed ||
       settings.operation != Population::OperationMode::Minimize)
   {
      throw GAFatalException(__FILE__, __LINE__,
                             "BinPacking requires minimization and two fixed 256-state genes per part");
   }
}

int BinPacking::areaLowerBound() const
{
   const long long sheetArea = static_cast<long long>(sheetWidth_) * sheetHeight_;
   return static_cast<int>(totalArea_ / sheetArea + (totalArea_ % sheetArea != 0));
}

BinPacking::Layout BinPacking::decode(const BaseString& genes) const
{
   const int count = static_cast<int>(parts_.size());
   if (genes.length() != count * 2 || genes.states() != kGeneStates)
   {
      throw GAFatalException(__FILE__, __LINE__, "BinPacking candidate has the wrong length or alphabet");
   }

   std::vector<int> order(count);
   std::iota(order.begin(), order.end(), 0);
   std::sort(order.begin(), order.end(),
             [&genes](int a, int b)
             {
                const int left = genes.valueAt(a), right = genes.valueAt(b);
                return left == right ? a < b : left < right;
             });

   struct Region
   {
      int x;
      int y;
      int width;
      int height;
   };
   std::vector<std::vector<Region>> sheets;
   Layout layout;
   for (int index : order)
   {
      const Part& part = parts_[index];
      bool rotated = allowRotation_ && genes.valueAt(count + index) >= kGeneStates / 2;
      int width = rotated ? part.height : part.width;
      int height = rotated ? part.width : part.height;
      // If only one orientation fits a fresh sheet, enforce that orientation.
      if (width > sheetWidth_ || height > sheetHeight_)
      {
         std::swap(width, height);
         rotated = !rotated;
      }

      int sheet = -1, region = -1;
      for (int s = 0; s < static_cast<int>(sheets.size()) && sheet < 0; ++s)
      {
         for (int r = 0; r < static_cast<int>(sheets[s].size()); ++r)
         {
            if (width <= sheets[s][r].width && height <= sheets[s][r].height)
            {
               sheet = s;
               region = r;
               break;
            }
         }
      }
      if (sheet < 0)
      {
         sheet = static_cast<int>(sheets.size());
         region = 0;
         sheets.push_back({{0, 0, sheetWidth_, sheetHeight_}});
         layout.usedArea.push_back(0);
      }

      const Region free = sheets[sheet][region];
      sheets[sheet].erase(sheets[sheet].begin() + region);
      layout.placements.push_back({index, sheet, free.x, free.y, width, height, rotated});
      layout.usedArea[sheet] += static_cast<long long>(width) * height;
      // Two disjoint residual regions: first a horizontal cut across this
      // region, then a vertical cut across the part's band. Recursion keeps
      // every layout guillotine-cuttable and prevents overlap by construction.
      if (free.width > width)
      {
         sheets[sheet].push_back({free.x + width, free.y, free.width - width, height});
      }
      if (free.height > height)
      {
         sheets[sheet].push_back({free.x, free.y + height, free.width, free.height - height});
      }
   }
   return layout;
}

double BinPacking::evaluateFitness(const BaseString& genes)
{
   const Layout layout = decode(genes);
   const double sheetArea = static_cast<double>(sheetWidth_) * sheetHeight_;
   // Sheet count dominates; prefer leaving less material on the last sheet
   // when counts tie, to encourage moving parts onto earlier sheets.
   return layout.usedArea.size() + 0.5 * layout.usedArea.back() / sheetArea;
}

bool BinPacking::hasReachedSolution(const Population&, const BaseString& genes, double) const
{
   return static_cast<int>(decode(genes).usedArea.size()) == areaLowerBound();
}

void BinPacking::printCandidate(const BaseString& genes, std::ostream& out) const
{
   const Layout layout = decode(genes);
   const long long stockArea = static_cast<long long>(layout.usedArea.size()) * sheetWidth_ * sheetHeight_;
   out << "Packing: sheets=" << layout.usedArea.size() << " lower-bound=" << areaLowerBound()
       << " unused-area=" << (stockArea - totalArea_) << " | order:";
   for (const Placement& placement : layout.placements)
   {
      out << ' ' << placement.part + 1 << (placement.rotated ? "R" : "");
   }
   out << " ::";
}

void BinPacking::writeInput(std::ostream& out) const
{
   out << "Problem input:\n"
       << "  problem           : 2D bin packing / guillotine cutting stock\n"
       << "  sheet             : " << sheetWidth_ << " x " << sheetHeight_ << '\n'
       << "  rotation          : " << (allowRotation_ ? "90 degrees allowed" : "disabled") << '\n'
       << "  parts             : " << parts_.size() << '\n'
       << "  total part area   : " << totalArea_ << '\n'
       << "  area lower bound  : " << areaLowerBound() << " sheets\n"
       << "  decoder           : first-fit guillotine (zero kerf)\n";
   for (int i = 0; i < static_cast<int>(parts_.size()); ++i)
   {
      out << "    part " << std::setw(2) << i + 1 << " : " << parts_[i].width << " x " << parts_[i].height
          << '\n';
   }
   out << '\n';
}

void BinPacking::writeVisualizationJson(const BaseString& genes, std::ostream& out) const
{
   const Layout layout = decode(genes);
   out << "{ \"type\": \"bin_packing\", \"sheet_width\": " << sheetWidth_
       << ", \"sheet_height\": " << sheetHeight_ << ", \"sheet_count\": " << layout.usedArea.size()
       << ", \"lower_bound\": " << areaLowerBound() << ", \"total_part_area\": " << totalArea_
       << ", \"placements\": [";
   for (std::size_t i = 0; i < layout.placements.size(); ++i)
   {
      const Placement& p = layout.placements[i];
      if (i)
      {
         out << ',';
      }
      out << "{\"part\":" << p.part << ",\"sheet\":" << p.sheet << ",\"x\":" << p.x << ",\"y\":" << p.y
          << ",\"width\":" << p.width << ",\"height\":" << p.height
          << ",\"rotated\":" << (p.rotated ? "true" : "false") << '}';
   }
   out << "] }";
}
