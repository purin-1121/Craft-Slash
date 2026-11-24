#include "../Common/Manager/Resources/JsonReloadSignal.h"
#include <cassert>
#include <iostream>

int main()
{
    JsonReloadSignal signal;
    int live = 0, expired = 0;
    auto connection = signal.Subscribe([&] { ++live; });
    {
        auto temporary = signal.Subscribe([&] { ++expired; });
        signal.Publish();
    }
    signal.Publish();
    assert(live == 2 && expired == 1);
    auto moved = std::move(connection);
    signal.Publish();
    assert(live == 3);
    moved = {};
    signal.Publish();
    assert(live == 3);

    JsonReloadSignal mutations;
    JsonReloadSubscription late, removed;
    int lateCalls = 0, removedCalls = 0;
    auto first = mutations.Subscribe([&]
    {
        removed = {};
        late = mutations.Subscribe([&] { ++lateCalls; });
    });
    removed = mutations.Subscribe([&] { ++removedCalls; });
    mutations.Publish();
    assert(removedCalls == 0 && lateCalls == 0);
    first = {};
    mutations.Publish();
    assert(lateCalls == 1);

    JsonReloadSubscription survivor;
    {
        JsonReloadSignal shortLived;
        survivor = shortLived.Subscribe([] {});
    }
    survivor = {};
    std::cout << "JsonReloadSignal lifecycle tests passed\n";
}