#include <QCoreApplication>
#include <QString>
#include <QESCore/MethodRegistry.h>
#include <QESCore/Module.h>
#include "EventBus.h"
#include "CrossBenchmark.h"
#include "RouteCorrectness.h"
#include "DispatchLifetime.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#if defined(_MSC_VER)
#define BENCHMARK_NOINLINE __declspec(noinline)
#else
#define BENCHMARK_NOINLINE __attribute__((noinline))
#endif

namespace {

volatile std::uint64_t g_sink = 0;
std::size_t g_failures = 0;
std::thread::id g_probeThread;
std::size_t g_probeCalls = 0;

void expect(bool condition, const std::string& message)
{
    if (condition) {
        return;
    }
    ++g_failures;
    std::cerr << "FAIL: " << message << std::endl;
}

class ThreadProbeSubscriber : public QES::Module
{
public:
    ON(benchThreadProbe, onProbe)
    void onProbe();
};

void ThreadProbeSubscriber::onProbe()
{
    g_probeThread = std::this_thread::get_id();
    ++g_probeCalls;
}

class IntVoidSubscriber : public QES::Module
{
public:
    ON(benchIntVoid, onValue)
    BENCHMARK_NOINLINE void onValue(int value);
};

void IntVoidSubscriber::onValue(int value)
{
    g_sink = g_sink + static_cast<std::uint64_t>(value);
}

class StringVoidSubscriber : public QES::Module
{
public:
    ON(benchStringVoid, onValue)
    BENCHMARK_NOINLINE void onValue(const std::string& value);
};

void StringVoidSubscriber::onValue(const std::string& value)
{
    g_sink = g_sink + value.size() + static_cast<unsigned char>(value[0]);
}

class IntRequestSubscriber : public QES::Module
{
public:
    ON(benchIntRequest, onRequest)
    BENCHMARK_NOINLINE int onRequest(int value);
};

int IntRequestSubscriber::onRequest(int value)
{
    const int result = value * 2 + 1;
    g_sink = g_sink + static_cast<std::uint64_t>(result);
    return result;
}

class BenchmarkPublisher : public QES::Publisher
{
public:
    PB(benchThreadProbe)
    PB(benchIntVoid, int)
    PB(benchStringVoid, const std::string&)
    PB(benchIntRequest, int)
};

typedef std::function<void(std::size_t)> BatchOperation;

struct Sample
{
    std::string scenario;
    std::size_t subscribers;
    std::size_t round;
    std::string method;
    std::size_t iterations;
    double batchNs;
};

struct Summary
{
    double p50;
    double p95;
    double p99;
    double minimum;
    double maximum;
};

double batchNs(const BatchOperation& operation, std::size_t iterations)
{
    const std::chrono::steady_clock::time_point begin = std::chrono::steady_clock::now();
    operation(iterations);
    return std::chrono::duration<double, std::nano>(
        std::chrono::steady_clock::now() - begin).count();
}

std::size_t calibrate(const BatchOperation& operation)
{
    const double targetNs = 3000000.0;
    std::size_t iterations = 1;

    while (iterations <= 1048576) {
        const double elapsed = batchNs(operation, iterations);
        if (elapsed >= targetNs) {
            break;
        }
        iterations *= 2;
    }
    return iterations;
}

double percentile(const std::vector<double>& sorted, double ratio)
{
    const double position = static_cast<double>(sorted.size() - 1) * ratio;
    const std::size_t lower = static_cast<std::size_t>(std::floor(position));
    const std::size_t upper = static_cast<std::size_t>(std::ceil(position));
    const double fraction = position - static_cast<double>(lower);
    return sorted[lower] + (sorted[upper] - sorted[lower]) * fraction;
}

Summary summarize(std::vector<double> values)
{
    std::sort(values.begin(), values.end());
    Summary result;
    result.minimum = values.front();
    result.maximum = values.back();
    result.p50 = percentile(values, 0.50);
    result.p95 = percentile(values, 0.95);
    result.p99 = percentile(values, 0.99);
    return result;
}

void measure(const std::string& scenario,
             std::size_t subscriberCount,
             const BatchOperation& direct,
             const BatchOperation& bus,
             std::vector<Sample>& samples)
{
    const std::size_t rounds = 21;
    const std::size_t iterations = calibrate(bus);

    batchNs(direct, iterations);
    batchNs(bus, iterations);

    std::vector<double> directSamples;
    std::vector<double> busSamples;
    directSamples.reserve(rounds);
    busSamples.reserve(rounds);

    for (std::size_t round = 0; round < rounds; ++round) {
        double directNs = 0.0;
        double busNs = 0.0;

        // 交替测量顺序，降低固定先后顺序带来的缓存与环境偏差。
        if ((round & 1) == 0) {
            directNs = batchNs(direct, iterations);
            busNs = batchNs(bus, iterations);
        } else {
            busNs = batchNs(bus, iterations);
            directNs = batchNs(direct, iterations);
        }

        const double directPerEvent = directNs / static_cast<double>(iterations);
        const double busPerEvent = busNs / static_cast<double>(iterations);
        directSamples.push_back(directPerEvent);
        busSamples.push_back(busPerEvent);

        Sample sample;
        sample.scenario = scenario;
        sample.subscribers = subscriberCount;
        sample.round = round;
        sample.iterations = iterations;

        sample.method = "direct";
        sample.batchNs = directNs;
        samples.push_back(sample);

        sample.method = "eventbus";
        sample.batchNs = busNs;
        samples.push_back(sample);
    }

    const Summary directSummary = summarize(directSamples);
    const Summary busSummary = summarize(busSamples);
    const double overhead = busSummary.p50 / directSummary.p50;
    const double spread = (busSummary.p95 - busSummary.p50) / busSummary.p50;

    std::cout << std::fixed << std::setprecision(2)
              << scenario << ','
              << subscriberCount << ','
              << iterations << ','
              << directSummary.p50 << ','
              << busSummary.p50 << ','
              << overhead << ','
              << directSummary.p95 << ','
              << busSummary.p95 << ','
              << busSummary.p99 << ','
              << spread << std::endl;
}

template<typename T>
void createSubscribers(std::vector<std::unique_ptr<T> >& subscribers, std::size_t count)
{
    subscribers.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        subscribers.push_back(std::unique_ptr<T>(new T()));
    }
}

void runIntVoid(std::size_t count,
                BenchmarkPublisher& publisher,
                std::vector<Sample>& samples)
{
    std::vector<std::unique_ptr<IntVoidSubscriber> > subscribers;
    createSubscribers(subscribers, count);

    g_sink = 0;
    for (std::size_t i = 0; i < subscribers.size(); ++i) {
        subscribers[i]->onValue(7);
    }
    const std::uint64_t directResult = g_sink;

    g_sink = 0;
    publisher.post_benchIntVoid(7);
    const std::uint64_t busResult = g_sink;
    expect(directResult == busResult, "int void direct/eventbus result mismatch");

    BatchOperation direct = [&subscribers](std::size_t iterations) {
        for (std::size_t i = 0; i < iterations; ++i) {
            const int value = static_cast<int>(i & 7);
            for (std::size_t j = 0; j < subscribers.size(); ++j) {
                subscribers[j]->onValue(value);
            }
        }
    };
    BatchOperation bus = [&publisher](std::size_t iterations) {
        for (std::size_t i = 0; i < iterations; ++i) {
            publisher.post_benchIntVoid(static_cast<int>(i & 7));
        }
    };

    measure("int_void", count, direct, bus, samples);
}

void runDynamicIntVoid(std::size_t count,
                       BenchmarkPublisher& publisher,
                       std::vector<Sample>& samples)
{
    std::vector<std::unique_ptr<IntVoidSubscriber> > subscribers;
    createSubscribers(subscribers, count);

    g_sink = 0;
    for (std::size_t i = 0; i < subscribers.size(); ++i) {
        subscribers[i]->onValue(7);
    }
    const std::uint64_t directResult = g_sink;

    g_sink = 0;
    publisher.postEvent("benchIntVoid", 7);
    const std::uint64_t busResult = g_sink;
    expect(directResult == busResult, "dynamic int void direct/eventbus result mismatch");

    BatchOperation direct = [&subscribers](std::size_t iterations) {
        for (std::size_t i = 0; i < iterations; ++i) {
            const int value = static_cast<int>(i & 7);
            for (std::size_t j = 0; j < subscribers.size(); ++j) {
                subscribers[j]->onValue(value);
            }
        }
    };
    BatchOperation bus = [&publisher](std::size_t iterations) {
        for (std::size_t i = 0; i < iterations; ++i) {
            publisher.postEvent("benchIntVoid", static_cast<int>(i & 7));
        }
    };

    measure("dynamic_int_void", count, direct, bus, samples);
}

void runStringVoid(std::size_t count,
                   BenchmarkPublisher& publisher,
                   std::vector<Sample>& samples)
{
    std::vector<std::unique_ptr<StringVoidSubscriber> > subscribers;
    createSubscribers(subscribers, count);
    const std::string payload(64, 'q');

    g_sink = 0;
    for (std::size_t i = 0; i < subscribers.size(); ++i) {
        subscribers[i]->onValue(payload);
    }
    const std::uint64_t directResult = g_sink;

    g_sink = 0;
    publisher.post_benchStringVoid(payload);
    const std::uint64_t busResult = g_sink;
    expect(directResult == busResult, "string void direct/eventbus result mismatch");

    BatchOperation direct = [&subscribers, &payload](std::size_t iterations) {
        for (std::size_t i = 0; i < iterations; ++i) {
            for (std::size_t j = 0; j < subscribers.size(); ++j) {
                subscribers[j]->onValue(payload);
            }
        }
    };
    BatchOperation bus = [&publisher, &payload](std::size_t iterations) {
        for (std::size_t i = 0; i < iterations; ++i) {
            publisher.post_benchStringVoid(payload);
        }
    };

    measure("string64_void", count, direct, bus, samples);
}

void runIntRequest(std::size_t count,
                   BenchmarkPublisher& publisher,
                   std::vector<Sample>& samples)
{
    std::vector<std::unique_ptr<IntRequestSubscriber> > subscribers;
    createSubscribers(subscribers, count);

    g_sink = 0;
    int directValue = 0;
    for (std::size_t i = 0; i < subscribers.size(); ++i) {
        const int value = subscribers[i]->onRequest(7);
        if (i == 0) {
            directValue = value;
        }
    }
    const std::uint64_t directResult = g_sink;

    g_sink = 0;
    const QES::AnyType busAny = publisher.invoke_benchIntRequest(7);
    expect(!busAny.isEmpty(), "int request returned empty AnyType");
    const int busValue = busAny.get<int>();
    const std::uint64_t busResult = g_sink;
    expect(directResult == busResult, "int request direct/eventbus sink mismatch");
    expect(directValue == busValue, "int request direct/eventbus return mismatch");

    BatchOperation direct = [&subscribers](std::size_t iterations) {
        std::uint64_t results = 0;
        for (std::size_t i = 0; i < iterations; ++i) {
            const int input = static_cast<int>(i & 7);
            for (std::size_t j = 0; j < subscribers.size(); ++j) {
                const int value = subscribers[j]->onRequest(input);
                if (j == 0) {
                    results += static_cast<std::uint64_t>(value);
                }
            }
        }
        g_sink = g_sink + results;
    };
    BatchOperation bus = [&publisher](std::size_t iterations) {
        std::uint64_t results = 0;
        for (std::size_t i = 0; i < iterations; ++i) {
            results += static_cast<std::uint64_t>(
                publisher.invoke_benchIntRequest(static_cast<int>(i & 7)).get<int>());
        }
        g_sink = g_sink + results;
    };

    measure("int_request", count, direct, bus, samples);
}

bool writeSamples(const QString& path, const std::vector<Sample>& samples)
{
    std::ofstream output(path.toLocal8Bit().constData(), std::ios::trunc);
    if (!output) {
        return false;
    }

    output << "scenario,subscribers,round,method,iterations,batch_ns,ns_per_event\n";
    output << std::fixed << std::setprecision(4);
    for (std::size_t i = 0; i < samples.size(); ++i) {
        const Sample& sample = samples[i];
        output << sample.scenario << ','
               << sample.subscribers << ','
               << sample.round << ','
               << sample.method << ','
               << sample.iterations << ','
               << sample.batchNs << ','
               << sample.batchNs / static_cast<double>(sample.iterations) << '\n';
    }
    return true;
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication application(argc, argv);
    QES::EventBusManager::setManualDriveThread(std::this_thread::get_id());
    QES::EventBusManager::getCurrentEventBus();

    expect(QESCoreBench::runRouteCorrectnessChecks(), "route correctness checks failed");
    expect(QESCoreBench::runDispatchLifetimeChecks(), "dispatch lifetime checks failed");

    BenchmarkPublisher publisher;

    {
        ThreadProbeSubscriber probe;
        publisher.post_benchThreadProbe();
        expect(g_probeCalls == 1, "thread probe call count mismatch");
        expect(g_probeThread == std::this_thread::get_id(),
               "handler did not execute on publisher thread");
    }

    if (g_failures != 0) {
        return 1;
    }

    const std::size_t counts[] = { 1, 10, 100 };
    std::vector<Sample> samples;

    std::cout << "scenario,subscribers,iterations,direct_p50_ns,eventbus_p50_ns,"
                 "eventbus_over_direct,direct_p95_ns,eventbus_p95_ns,"
                 "eventbus_p99_ns,eventbus_p95_p50_spread" << std::endl;

    try {
        for (std::size_t i = 0; i < 3; ++i) {
            runIntVoid(counts[i], publisher, samples);
        }
        for (std::size_t i = 0; i < 3; ++i) {
            runDynamicIntVoid(counts[i], publisher, samples);
        }
        for (std::size_t i = 0; i < 3; ++i) {
            runStringVoid(counts[i], publisher, samples);
        }
        for (std::size_t i = 0; i < 3; ++i) {
            runIntRequest(counts[i], publisher, samples);
        }

        expect(QESCoreBench::runCrossThreadBenchmarks(), "cross-thread benchmark failed");
        expect(QESCoreBench::runCrossDllBenchmarks(), "cross-DLL benchmark failed");
    } catch (const std::exception& error) {
        std::cerr << "Benchmark exception: " << error.what() << std::endl;
        return 2;
    }

    const QString outputPath = QCoreApplication::applicationDirPath()
        + QStringLiteral("/CoreBenchmark-results.csv");
    if (!writeSamples(outputPath, samples)) {
        std::cerr << "Cannot write benchmark samples" << std::endl;
        return 3;
    }

    std::cout << "raw_samples=" << outputPath.toLocal8Bit().constData() << std::endl;
    std::cout << "correctness_failures=" << g_failures << std::endl;
    return g_failures == 0 ? 0 : 1;
}
