// Active expiration: removeExpired() deletes expired keys of every type
// without touching keys that have no TTL or a TTL in the future.

#include "storage/KeyValueStore.h"

#include <cassert>
#include <chrono>
#include <iostream>
#include <thread>

int main() {
    KeyValueStore store;

    store.set("short", "1");
    store.set("long", "2");
    store.set("forever", "3");
    store.hashSet("hash", "field", "value");

    assert(store.expire("short", 1));
    assert(store.expire("long", 100));
    assert(store.expire("hash", 1));

    // Nothing has expired yet.
    assert(store.removeExpired() == 0);
    assert(store.size() == 4);

    std::this_thread::sleep_for(std::chrono::milliseconds(1200));

    // Expired keys are hidden from reads even before the sweep runs.
    std::string value;
    assert(!store.get("short", value));
    assert(!store.exists("hash"));
    assert(store.ttl("short") == -2);

    // The sweep removes exactly the two expired keys.
    assert(store.removeExpired() == 2);
    assert(store.removeExpired() == 0);
    assert(store.size() == 2);

    assert(store.get("long", value) && value == "2");
    assert(store.get("forever", value) && value == "3");
    assert(store.ttl("forever") == -1);

    // DEL and EXISTS now cover lists and sets too.
    store.listPushBack("list", "a");
    store.setAdd("set", "m");
    assert(store.exists("list"));
    assert(store.exists("set"));
    assert(store.del("list"));
    assert(store.del("set"));
    assert(!store.exists("list"));
    assert(!store.exists("set"));

    std::cout << "All TTL sweep tests passed." << std::endl;

    return 0;
}
