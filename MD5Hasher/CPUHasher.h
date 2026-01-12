#pragma once
#ifndef CPU_HASHER_H
#define CPU_HASHER_H

#include "MD5Hasher.h"
#include <windows.h>

struct MemoryThreadData {
    size_t threadId;
    const uint8_t* paddedData;
    size_t startBlock;
    size_t endBlock;
    MD5Context* sharedContext;
    HANDLE canStart;
    HANDLE finished;
    CRITICAL_SECTION* cs;
};

struct ChunkProcessData {
    size_t chunkNumber;
    std::vector<uint8_t> chunkData;
    MD5Context* sharedContext;
    HANDLE canStart;
    HANDLE finished;
    CRITICAL_SECTION* cs;
};

class CPUHasher : public MD5Hasher {
public:
    CPUHasher();
    std::string calculateFromMemory(const std::vector<uint8_t>& data) override;
    std::string calculateFromFile(const std::string& filename) override;
    std::string getName() const override { return "CPU (WinAPI потоки)"; }

private:
    DWORD numCores;
    static DWORD WINAPI memoryThreadFunction(LPVOID param);
    static DWORD WINAPI chunkProcessFunction(LPVOID param);
};

#endif