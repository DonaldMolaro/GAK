OUTPUT = GA
# Smallest complete program using the library; the JOSS paper prints it.
MINIMAL = onemax
TEST_OUTPUT = example_tests
CXX ?= c++
CXXFLAGS ?= -O2 -g -std=c++14
WARNING_FLAGS = -Wall -Wextra -Wpedantic
CPPFLAGS ?=
override CPPFLAGS += -I../include -I../src
DEPFLAGS = -MMD -MP
LDFLAGS ?=
override LDFLAGS += -L../src
override LDLIBS += -lga -lm
LLVM_PROFDATA ?= $(shell if command -v xcrun >/dev/null 2>&1; then xcrun --find llvm-profdata; else command -v llvm-profdata; fi)
LLVM_COV ?= $(shell if command -v xcrun >/dev/null 2>&1; then xcrun --find llvm-cov; else command -v llvm-cov; fi)
PROFRAW = coverage.profraw
PROFDATA = coverage.profdata
TEXT_REPORT = coverage.txt

override CXXFLAGS += $(WARNING_FLAGS)
# Never fuse a*b + c into one rounding step: GCC and Clang fuse differently,
# which changes fitness values in the last bit and makes fixed-seed runs
# diverge between compilers.
override CXXFLAGS += -ffp-contract=off
# Mode R runs its restarts on threads.
override CXXFLAGS += -pthread
override LDFLAGS += -pthread

ifeq ($(COVERAGE),1)
override CXXFLAGS += -fprofile-instr-generate -fcoverage-mapping
override LDFLAGS += -fprofile-instr-generate
endif

SRCS = GA.cc spell.cc alpha.cc dome.cc ts.cc f6.cc nqueens.cc knapsack.cc latinsquare.cc sudoku.cc sudoku_constrained.cc graphcoloring.cc timetable.cc dataset.cc expression.cc regression.cc binpacking.cc qap.cc
OBJS = $(SRCS:.cc=.o)
EXAMPLE_SRCS = spell.cc alpha.cc dome.cc ts.cc f6.cc nqueens.cc knapsack.cc latinsquare.cc sudoku.cc sudoku_constrained.cc graphcoloring.cc timetable.cc dataset.cc expression.cc regression.cc binpacking.cc qap.cc test_main.cc
EXAMPLE_OBJS = $(EXAMPLE_SRCS:.cc=.o)
DEPS = $(OBJS:.o=.d) $(EXAMPLE_OBJS:.o=.d) $(MINIMAL).d

.PHONY: all clean FORCE test run-tests coverage course-check cli-check experiment-check

all: $(OUTPUT) $(MINIMAL)

test: $(TEST_OUTPUT) run-tests

$(OUTPUT): $(OBJS) ../src/libga.a
	$(CXX) $(LDFLAGS) -o $@ $(OBJS) $(LDLIBS)

$(MINIMAL): $(MINIMAL).o ../src/libga.a
	$(CXX) $(LDFLAGS) -o $@ $(MINIMAL).o $(LDLIBS)

$(TEST_OUTPUT): $(EXAMPLE_OBJS) ../src/libga.a
	$(CXX) $(LDFLAGS) -o $@ $(EXAMPLE_OBJS) $(LDLIBS)

# Always ask the library's own (incremental) Makefile to bring libga.a up
# to date. Without FORCE this rule ran only when libga.a was missing, so
# building here after the library sources changed linked against a stale
# library whose structure layouts no longer matched the headers.
../src/libga.a: FORCE
	$(MAKE) -C ../src COVERAGE=$(COVERAGE)

FORCE:

%.o: %.cc
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(DEPFLAGS) -c -o $@ $<

test_main.o: override CPPFLAGS += -DGAK_TESTING

run-tests: $(TEST_OUTPUT)
	./$(TEST_OUTPUT)

course-check: $(OUTPUT)
	./check_labs.sh

cli-check: $(OUTPUT) $(MINIMAL)
	./check_cli.sh

experiment-check: $(OUTPUT)
	./sweep_runs.sh K /tmp/gak-experiment-check 1 2 -- --population 12 --trials 24

coverage: $(TEST_OUTPUT)
	LLVM_PROFILE_FILE=$(PROFRAW) ./$(TEST_OUTPUT)
	$(LLVM_PROFDATA) merge -sparse $(PROFRAW) -o $(PROFDATA)
	$(LLVM_COV) report ./$(TEST_OUTPUT) -instr-profile=$(PROFDATA)
	$(LLVM_COV) show ./$(TEST_OUTPUT) -instr-profile=$(PROFDATA) > $(TEXT_REPORT)

clean:
	rm -f *~ *.o core *.d $(OUTPUT) $(MINIMAL) $(TEST_OUTPUT) $(PROFRAW) $(PROFDATA) $(TEXT_REPORT) *.gcda *.gcno *.gcov

-include $(DEPS)
