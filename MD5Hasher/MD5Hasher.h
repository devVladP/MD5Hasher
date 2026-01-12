#pragma once
#ifndef MD5_HASHER_H
#define MD5_HASHER_H

#include <windows.h>
#include <vector>
#include <string>
#include <cstdint>

const size_t CHUNK_SIZE = 4 * 1024 * 1024;

class MD5Hasher {
public:
    virtual ~MD5Hasher() = default;
    virtual std::string calculateFromMemory(const std::vector<uint8_t>& data) = 0;
    virtual std::string calculateFromFile(const std::string& filename) = 0;
    virtual std::string getName() const = 0;
};

struct MD5Context {
    uint32_t a0, b0, c0, d0;
    uint64_t totalLength;
    std::vector<uint8_t> buffer;

    MD5Context() : a0(0x67452301), b0(0xefcdab89), c0(0x98badcfe), d0(0x10325476), totalLength(0) {}
};

#endif