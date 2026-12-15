#include "CrossBenchmark.h"

#include <QCoreApplication>

#include <fstream>
#include <iomanip>
#include <iostream>

namespace QESCoreBench {
namespace {

double crossPercentile(const std::vector<double>& sorted, double ratio)
{
    const double position = static_cast<double>(sorted.size() - 1) * ratio;
    const std::size_t lower = static_cast<std::size_t>(std::floor(position));
    const std::size_t upper = static_cast<std::size_t>(std::ceil(position));
    const double fraction = position - static_cast<double>(lower);
    return sorted[lower] + (sorted[upper] - sorted[lower]) * fraction;
}

} // namespace

CrossSummary summarizeCross(std::vector<double> values)
{
    std::sort(values.begin(), values.end());
    CrossSummary result;
    result.minimum = values.front();
    result.maximum = values.back();
    result.p50 = crossPercentile(values, 0.50);
    result.p95 = crossPercentile(values, 0.95);
    result.p99 = crossPercentile(values, 0.99);
    return result;
}

void printCrossSummary(const std::string& scenario,
                       std::size_t subscriberCount,
                       const std::string& method,
                       std::size_t iterations,
                       const CrossSummary& summary)
{
    const double spread = (summary.p95 - summary.p50) / summary.p50;
    std::cout << std::fixed << std::setprecision(2)
              << scenario << ','
              << subscriberCount << ','
              << method << ','
              << iterations << ','
              << summary.p50 << ','
              << summary.p95 << ','
              << summary.p99 << ','
              << spread << std::endl;
}

bool writeCrossSamples(const QString& fileName, const std::vector<CrossSample>& samples)
{
    const QString path = QCoreApplication::applicationDirPath() + '/' + fileName;
    std::ofstream output(path.toLocal8Bit().constData(), std::ios::trunc);
    if (!output) {
        return false;
    }

    output << "scenario,subscribers,round,method,iterations,batch_ns,ns_per_event\n";
    output << std::fixed << std::setprecision(4);
    for (std::size_t i = 0; i < samples.size(); ++i) {
        const CrossSample& sample = samples[i];
        output << sample.scenario << ','
               << sample.subscribers << ','
               << sample.round << ','
               << sample.method << ','
               << sample.iterations << ','
               << sample.batchNs << ','
               << sample.batchNs / static_cast<double>(sample.iterations) << '\n';
    }

    std::cout << "raw_samples=" << path.toLocal8Bit().constData() << std::endl;
    return true;
}

} // namespace QESCoreBench
