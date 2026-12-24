// Benchmark.hpp
// Micro-benchmark comparing the two storage strategies on the same data.
//
// This exists because the project's central "open issue" is: which structure
// should a dictionary use?  Rather than argue from theory alone, the CLI can
// print measured numbers (build time, exact lookup, prefix scan) for the
// currently loaded word list.  Results are indicative, not a rigorous
// scientific benchmark: the sample is small and the machine is shared.

#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "dictionary/Types.hpp"

namespace dictionary {

struct BenchmarkResult {
    std::size_t entries = 0;
    double hashBuildMs = 0.0;
    double bstBuildMs = 0.0;
    std::size_t lookupIterations = 0;
    double hashLookupMs = 0.0;
    double bstLookupMs = 0.0;
    std::size_t prefixIterations = 0;
    double hashPrefixMs = 0.0;
    double bstPrefixMs = 0.0;
    std::size_t hashPrefixMatches = 0;
    std::size_t bstPrefixMatches = 0;
    std::size_t bstHeight = 0;
};

/// Runs the benchmark on a copy of `sample`.
BenchmarkResult runBenchmark(const std::vector<Entry>& sample,
                              std::size_t lookupIterations = 200000,
                              std::size_t prefixIterations = 5000,
                              const std::string& prefix = "a");

}  // namespace dictionary
