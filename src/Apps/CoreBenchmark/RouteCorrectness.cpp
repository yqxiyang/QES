#include "RouteCorrectness.h"

#include <QESCore/MethodRegistry.h>
#include <QESCore/Module.h>

#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <tuple>
#include <vector>

namespace QESCoreBench {
namespace {

std::size_t g_routeFailures = 0;
int g_staticValue = 0;

void checkRoute(bool condition, const std::string& message)
{
    if (condition) {
        return;
    }
    ++g_routeFailures;
    std::cerr << "FAIL: " << message << std::endl;
}

class DynamicSubscriber : public QES::Module
{
public:
    DynamicSubscriber() : calls(0), sum(0) {}

    ON(checkDynamic, onDynamic)

    void onDynamic(int value)
    {
        ++calls;
        sum += value;
    }

    int calls;
    int sum;
};

class DynamicPublisher : public QES::Publisher
{
public:
    PB(checkDynamic, int)
};

class IntOverloadSubscriber : public QES::Module
{
public:
    IntOverloadSubscriber() : calls(0) {}

    ON(checkOverloaded, onInt)

    void onInt(int) { ++calls; }

    int calls;
};

class StringOverloadSubscriber : public QES::Module
{
public:
    StringOverloadSubscriber() : calls(0) {}

    ON(checkOverloaded, onString)

    void onString(const std::string&) { ++calls; }

    int calls;
};

class IntOverloadPublisher : public QES::Publisher
{
public:
    PB(checkOverloaded, int)
};

class StringOverloadPublisher : public QES::Publisher
{
public:
    PB(checkOverloaded, const std::string&)
};

class FilterBase : public QES::Module
{
public:
    FilterBase() : sum(0) {}

    ON(checkFilter, onFilter)

    void onFilter(int value) { sum += value; }

    int sum;
};

class FilterChild : public FilterBase
{
};

class FilterOther : public QES::Module
{
public:
    FilterOther() : sum(0) {}

    ON(checkFilter, onFilter)

    void onFilter(int value) { sum += value; }

    int sum;
};

class ThrowSubscriber : public QES::Module
{
public:
    ON(checkException, onThrow)

    void onThrow()
    {
        throw std::runtime_error("expected route correctness exception");
    }
};

class SafeSubscriber : public QES::Module
{
public:
    SafeSubscriber() : calls(0) {}

    ON(checkException, onSafe)

    void onSafe() { ++calls; }

    int calls;
};

void staticRouteHandler(int value)
{
    g_staticValue += value;
}

void checkTokenIdentity()
{
    const QES::RouteToken intToken = QES::makeRouteToken<std::tuple<int> >("checkOverloaded");
    const QES::RouteToken sameToken = QES::makeRouteToken<std::tuple<const int&> >("checkOverloaded");
    const QES::RouteToken stringToken = QES::makeRouteToken<std::tuple<std::string> >("checkOverloaded");

    checkRoute(intToken.valid(), "route token is invalid");
    checkRoute(intToken.id == sameToken.id, "decayed route signatures produced different IDs");
    checkRoute(intToken.descriptor == sameToken.descriptor, "route descriptor is not stable");
    checkRoute(intToken.id != stringToken.id, "overloaded route signatures share one ID");

    std::vector<QES::RouteId> concurrentIds(4, 0);
    std::vector<std::thread> threads;
    for (std::size_t i = 0; i < concurrentIds.size(); ++i) {
        threads.push_back(std::thread([&concurrentIds, i]() {
            concurrentIds[i] = QES::makeRouteToken<std::tuple<int> >("checkConcurrent").id;
        }));
    }
    for (std::size_t i = 0; i < threads.size(); ++i) {
        threads[i].join();
    }
    for (std::size_t i = 0; i < concurrentIds.size(); ++i) {
        checkRoute(concurrentIds[i] != 0 && concurrentIds[i] == concurrentIds[0],
                   "concurrent intern produced inconsistent route IDs");
    }
    checkRoute(concurrentIds[0] != intToken.id && concurrentIds[0] != stringToken.id,
               "concurrent intern reused an existing route ID");
}

void checkDynamicAndOverloads()
{
    DynamicSubscriber subscriber;
    DynamicPublisher publisher;
    publisher.post_checkDynamic(5);
    publisher.postEvent("checkDynamic", 6);
    checkRoute(subscriber.calls == 2 && subscriber.sum == 11,
               "PB and dynamic string routes do not match");

    IntOverloadSubscriber intSubscriber;
    StringOverloadSubscriber stringSubscriber;
    IntOverloadPublisher intPublisher;
    StringOverloadPublisher stringPublisher;
    intPublisher.post_checkOverloaded(1);
    stringPublisher.post_checkOverloaded(std::string("value"));
    checkRoute(intSubscriber.calls == 1 && stringSubscriber.calls == 1,
               "same-name different-signature routes crossed");
}

void checkFilters()
{
    FilterBase base;
    FilterChild child;
    FilterOther other;
    DynamicPublisher publisher;

    publisher.postTo<FilterBase>("checkFilter", 1);
    checkRoute(base.sum == 1 && child.sum == 1 && other.sum == 0,
               "type filter does not preserve derived-class semantics");

    publisher.postTo(&child, "checkFilter", 2);
    checkRoute(base.sum == 1 && child.sum == 3 && other.sum == 0,
               "instance filter selected the wrong subscriber");

    publisher.postEvent("checkFilter", 4);
    checkRoute(base.sum == 5 && child.sum == 7 && other.sum == 4,
               "dynamic broadcast does not reach all matching subscribers");
}

void checkStaticAndExceptions()
{
    DynamicPublisher publisher;
    QES::MethodRegistry registry;
    QES::HandlerBase* handler = registry.reg("checkStatic", &staticRouteHandler);
    publisher.postEvent("checkStatic", 9);
    checkRoute(g_staticValue == 9, "static function handler was not invoked");
    checkRoute(registry.unreg("checkStatic", handler), "static handler unregistration failed");
    checkRoute(QES::FuncRegistry::instance()->findByName("checkStatic").empty(),
               "static handler remains registered after unreg");

    ThrowSubscriber throwing;
    SafeSubscriber safe;
    publisher.postEvent("checkException");
    checkRoute(safe.calls == 1, "one throwing handler blocked another handler");

    const QES::AnyType missing = publisher.requestEvent(
        "checkNoHandler", std::chrono::milliseconds(1), 0);
    checkRoute(missing.isEmpty(), "missing handler returned a non-empty result");
    checkRoute(!QES::RouteRegistry::instance()->find(
                   QES::RouteKey::make<std::tuple<int> >("checkNoHandler")).valid(),
               "unknown dynamic route was inserted into the global registry");

    handler = registry.reg("checkNoHandler", &staticRouteHandler);
    publisher.postEvent("checkNoHandler", 3);
    checkRoute(g_staticValue == 12, "late registration was blocked by a negative route cache");
    checkRoute(registry.unreg("checkNoHandler", handler),
               "late-registered handler unregistration failed");
}

} // namespace

bool runRouteCorrectnessChecks()
{
    g_routeFailures = 0;
    g_staticValue = 0;

    checkTokenIdentity();
    checkDynamicAndOverloads();
    checkFilters();
    checkStaticAndExceptions();

    std::cout << "route_correctness_failures=" << g_routeFailures << std::endl;
    return g_routeFailures == 0;
}

} // namespace QESCoreBench
