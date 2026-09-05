#include "persistence/AofManager.h"

#include <cassert>
#include <cstdio>
#include <iostream>
#include <string>

int main() {
    const std::string filename =
        "test_appendonly.aof";

    // Start with a clean test file.
    std::remove(
        filename.c_str()
    );

    AofManager aof(
        filename
    );

    // ========================================================
    // Test append
    // ========================================================

    bool success =
        aof.append(
            "*3\r\n"
            "$3\r\n"
            "SET\r\n"
            "$3\r\n"
            "foo\r\n"
            "$3\r\n"
            "bar\r\n"
        );

    assert(success);

    success =
        aof.append(
            "*2\r\n"
            "$3\r\n"
            "DEL\r\n"
            "$3\r\n"
            "foo\r\n"
        );

    assert(success);

    // ========================================================
    // Test load
    // ========================================================

    std::string contents;

    success =
        aof.load(
            contents
        );

    assert(success);

    const std::string expected =
        "*3\r\n"
        "$3\r\n"
        "SET\r\n"
        "$3\r\n"
        "foo\r\n"
        "$3\r\n"
        "bar\r\n"
        "*2\r\n"
        "$3\r\n"
        "DEL\r\n"
        "$3\r\n"
        "foo\r\n";

    assert(
        contents == expected
    );

    std::remove(
        filename.c_str()
    );

    std::cout
        << "All AOF manager tests passed."
        << std::endl;

    return 0;
}