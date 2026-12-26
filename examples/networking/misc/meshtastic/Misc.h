#pragma once

#include <cstdio>

class Misc {

private: // Variables: Follow these arrangements to optimize memory allignment
	//1. classes, structs, STL containers
	//2. pointers
	//3. primitive types (int, double)
	//4. bool and char

private: // Constructors and Destructors
    Misc() = delete;
    virtual ~Misc() = delete;
	
public: // Public Functions
static void printHex(const uint8_t *data, size_t len)
{
    printf("Hex length: %ld\n", (long)len);
    for (size_t offset = 0; offset < len; offset += 8) {
        size_t remaining = len - offset;
        size_t count = remaining < 8 ? remaining : 8;

        for (size_t i = 0; i < count; i++) {
            printf("%02X ", data[offset + i]);
        }
        printf("\n");
    }
}

private: // Private Functions
	
};
