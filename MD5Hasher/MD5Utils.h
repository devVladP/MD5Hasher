#pragma once
#ifndef MD5_UTILS_H
#define MD5_UTILS_H

#include "MD5Hasher.h"

class MD5Utils {
public:
    static void processBlock(const uint8_t* block, MD5Context& ctx);
    static std::vector<uint8_t> padData(const std::vector<uint8_t>& data);
    static void updateContext(MD5Context& ctx, const uint8_t* data, size_t length);
    static std::vector<uint8_t> createFinalBlock(const MD5Context& ctx);
    static void finalize(MD5Context& ctx);
    static std::string contextToString(const MD5Context& ctx);

private:
    static const uint32_t K[64];
    static const uint32_t S[64];
    static uint32_t leftRotate(uint32_t x, uint32_t c);
};

#endif