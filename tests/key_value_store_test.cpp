#include "storage/KeyValueStore.h"

#include <cassert>
#include <iostream>
#include <string>

void testSetAndGet() {
    KeyValueStore store;

    bool result =
        store.set("name", "Prashanth");

    assert(result);
    assert(store.size() == 1);

    std::string value;

    bool found =
        store.get("name", value);

    assert(found);
    assert(value == "Prashanth");
}

void testUpdate() {
    KeyValueStore store;

    store.set("name", "Alice");
    store.set("name", "Bob");

    assert(store.size() == 1);

    std::string value;

    bool found =
        store.get("name", value);

    assert(found);
    assert(value == "Bob");
}

void testMissingKey() {
    KeyValueStore store;

    std::string value;

    bool found =
        store.get("missing", value);

    assert(!found);
}

void testExists() {
    KeyValueStore store;

    assert(!store.exists("name"));

    store.set("name", "Prashanth");

    assert(store.exists("name"));
}

void testDelete() {
    KeyValueStore store;

    store.set("name", "Prashanth");

    assert(store.exists("name"));

    bool deleted =
        store.del("name");

    assert(deleted);
    assert(!store.exists("name"));
    assert(store.size() == 0);
}

void testDeleteMissingKey() {
    KeyValueStore store;

    bool deleted =
        store.del("missing");

    assert(!deleted);
}

void testKeys() {
    KeyValueStore store;

    store.set("name", "Prashanth");
    store.set("city", "Kharagpur");
    store.set("language", "C++");

    auto keys = store.keys();

    assert(keys.size() == 3);

    assert(
        store.exists("name")
    );

    assert(
        store.exists("city")
    );

    assert(
        store.exists("language")
    );
}

int main() {
    testSetAndGet();
    testUpdate();
    testMissingKey();
    testExists();
    testDelete();
    testDeleteMissingKey();
    testKeys();

    std::cout
        << "All key-value store tests passed."
        << std::endl;

    return 0;
}