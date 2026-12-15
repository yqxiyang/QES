#ifndef COREBENCH_CROSSBENCHMARK_H
#define COREBENCH_CROSSBENCHMARK_H

#include <QString>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

namespace QESCoreBench {

struct CrossSample
{
    std::string scenario;
    std::size_t subscribers;
    std::size_t round;
    std::string method;
    std::size_t iterations;
    double batchNs;
};

struct CrossSummary
{
    double p50;
    double p95;
    double p99;
    double minimum;
    double maximum;
};

template<typename F>
double timeCrossBatch(std::size_t iterations, F&& operation)
{
    const std::chrono::steady_clock::time_point begin = std::chrono::steady_clock::now();
    operation(iterations);
    return std::chrono::duration<double, std::nano>(
        std::chrono::steady_clock::now() - begin).count();
}

template<typename F>
std::size_t calibrateCross(F&& operation)
{
    const double targetNs = 3000000.0;
    std::size_t iterations = 1;
    while (iterations <= 1048576) {
        const double elapsed = timeCrossBatch(iterations, operation);
        if (elapsed >= targetNs) {
            break;
        }
        iterations *= 2;
    }
    return iterations;
}

CrossSummary summarizeCross(std::vector<double> values);
void printCrossSummary(const std::string& scenario,
                       std::size_t subscriberCount,
                       const std::string& method,
                       std::size_t iterations,
                       const CrossSummary& summary);
bool writeCrossSamples(const QString& fileName, const std::vector<CrossSample>& samples);

bool runCrossThreadBenchmarks();
bool runCrossDllBenchmarks();

} // namespace QESCoreBench

#endif // COREBENCH_CROSSBENCHMARK_H
