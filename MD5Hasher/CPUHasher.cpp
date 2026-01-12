#include "CPUHasher.h"
#include "MD5Utils.h"
#include <iostream>
#include <fstream>

CPUHasher::CPUHasher() {
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    numCores = sysInfo.dwNumberOfProcessors;
}

DWORD WINAPI CPUHasher::memoryThreadFunction(LPVOID param) {
    MemoryThreadData* data = (MemoryThreadData*)param;

    WaitForSingleObject(data->canStart, INFINITE);

    std::cout << "  Потік " << data->threadId << " обробляє блоки "
        << data->startBlock << "-" << data->endBlock - 1 << std::endl;

    EnterCriticalSection(data->cs);

    for (size_t i = data->startBlock; i < data->endBlock; i++) {
        MD5Utils::processBlock(data->paddedData + i * 64, *data->sharedContext);
    }

    LeaveCriticalSection(data->cs);

    std::cout << "  Потік " << data->threadId << " завершив роботу" << std::endl;

    SetEvent(data->finished);

    return 0;
}

DWORD WINAPI CPUHasher::chunkProcessFunction(LPVOID param) {
    ChunkProcessData* data = (ChunkProcessData*)param;

    WaitForSingleObject(data->canStart, INFINITE);

    std::cout << "  Потік обробляє чанк #" << data->chunkNumber
        << " (" << data->chunkData.size() << " байт)" << std::endl;

    EnterCriticalSection(data->cs);

    MD5Utils::updateContext(*data->sharedContext, data->chunkData.data(), data->chunkData.size());

    LeaveCriticalSection(data->cs);

    std::cout << "  Потік завершив обробку чанка #" << data->chunkNumber << std::endl;

    SetEvent(data->finished);

    return 0;
}

std::string CPUHasher::calculateFromMemory(const std::vector<uint8_t>& data) {
    std::cout << "Кількість ядер процесора: " << numCores << std::endl;
    std::cout << "Варіант 1: Обчислення MD5 для файлу завантаженого в пам'ять" << std::endl;
    std::cout << "Розмір даних: " << data.size() << " байт ("
        << (data.size() / 1024.0 / 1024.0) << " МБ)" << std::endl << std::endl;

    std::vector<uint8_t> paddedData = MD5Utils::padData(data);
    size_t numBlocks = paddedData.size() / 64;

    std::cout << "Кількість блоків: " << numBlocks << std::endl;

    if (numBlocks < numCores * 2) {
        std::cout << "Використовується послідовна обробка (мало блоків)" << std::endl;

        MD5Context ctx;
        for (size_t i = 0; i < numBlocks; i++) {
            MD5Utils::processBlock(paddedData.data() + i * 64, ctx);
        }
        return MD5Utils::contextToString(ctx);
    }

    std::cout << "Використовується " << numCores << " потоків з синхронізацією" << std::endl << std::endl;

    MD5Context sharedContext;
    CRITICAL_SECTION cs;
    InitializeCriticalSection(&cs);

    size_t blocksPerThread = numBlocks / numCores;
    size_t remainder = numBlocks % numCores;

    std::vector<MemoryThreadData> threadData(numCores);
    std::vector<HANDLE> threads(numCores);
    std::vector<HANDLE> canStartEvents(numCores);
    std::vector<HANDLE> finishedEvents(numCores);

    for (DWORD i = 0; i < numCores; i++) {
        canStartEvents[i] = CreateEvent(NULL, FALSE, FALSE, NULL);
        finishedEvents[i] = CreateEvent(NULL, FALSE, FALSE, NULL);
    }

    size_t currentBlock = 0;
    for (DWORD i = 0; i < numCores; i++) {
        size_t blocks = blocksPerThread + (i < remainder ? 1 : 0);

        threadData[i].threadId = i;
        threadData[i].paddedData = paddedData.data();
        threadData[i].startBlock = currentBlock;
        threadData[i].endBlock = currentBlock + blocks;
        threadData[i].sharedContext = &sharedContext;
        threadData[i].canStart = canStartEvents[i];
        threadData[i].finished = finishedEvents[i];
        threadData[i].cs = &cs;

        currentBlock += blocks;

        threads[i] = CreateThread(NULL, 0, memoryThreadFunction, &threadData[i], 0, NULL);
    }

    std::cout << "Послідовна обробка потоками:" << std::endl;

    for (DWORD i = 0; i < numCores; i++) {
        SetEvent(canStartEvents[i]);
        WaitForSingleObject(finishedEvents[i], INFINITE);
    }

    std::cout << std::endl << "Всі потоки завершили роботу" << std::endl;

    for (DWORD i = 0; i < numCores; i++) {
        CloseHandle(threads[i]);
        CloseHandle(canStartEvents[i]);
        CloseHandle(finishedEvents[i]);
    }

    DeleteCriticalSection(&cs);

    return MD5Utils::contextToString(sharedContext);
}

std::string CPUHasher::calculateFromFile(const std::string& filename) {
    std::cout << "Кількість ядер процесора: " << numCores << std::endl;
    std::cout << "Варіант 2: Обчислення MD5 з читанням файлу чанками по 4МБ" << std::endl;

    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("Не вдалося відкрити файл");
    }

    file.seekg(0, std::ios::end);
    size_t fileSize = file.tellg();
    file.seekg(0, std::ios::beg);

    std::cout << "Розмір файлу: " << fileSize << " байт ("
        << (fileSize / 1024.0 / 1024.0) << " МБ)" << std::endl;

    size_t numChunks = (fileSize + CHUNK_SIZE - 1) / CHUNK_SIZE;
    std::cout << "Кількість чанків: " << numChunks << std::endl << std::endl;

    MD5Context sharedContext;
    CRITICAL_SECTION cs;
    InitializeCriticalSection(&cs);

    std::vector<ChunkProcessData> chunkData;
    std::vector<HANDLE> threads;
    std::vector<HANDLE> canStartEvents;
    std::vector<HANDLE> finishedEvents;

    std::cout << "Читання та обробка файлу чанками:" << std::endl;

    for (size_t i = 0; i < numChunks; i++) {
        size_t chunkSize = (i == numChunks - 1) ? (fileSize - i * CHUNK_SIZE) : CHUNK_SIZE;

        std::vector<uint8_t> buffer(chunkSize);
        file.read((char*)buffer.data(), chunkSize);

        ChunkProcessData chunk;
        chunk.chunkNumber = i + 1;
        chunk.chunkData = std::move(buffer);
        chunk.sharedContext = &sharedContext;
        chunk.canStart = CreateEvent(NULL, FALSE, FALSE, NULL);
        chunk.finished = CreateEvent(NULL, FALSE, FALSE, NULL);
        chunk.cs = &cs;

        canStartEvents.push_back(chunk.canStart);
        finishedEvents.push_back(chunk.finished);

        chunkData.push_back(std::move(chunk));
    }

    for (size_t i = 0; i < numChunks; i++) {
        HANDLE thread = CreateThread(NULL, 0, chunkProcessFunction, &chunkData[i], 0, NULL);
        threads.push_back(thread);
    }

    std::cout << std::endl;

    for (size_t i = 0; i < numChunks; i++) {
        SetEvent(canStartEvents[i]);
        WaitForSingleObject(finishedEvents[i], INFINITE);
    }

    std::cout << std::endl << "Створення фінального блоку..." << std::endl;
    MD5Utils::finalize(sharedContext);

    for (size_t i = 0; i < numChunks; i++) {
        CloseHandle(threads[i]);
        CloseHandle(canStartEvents[i]);
        CloseHandle(finishedEvents[i]);
    }

    DeleteCriticalSection(&cs);
    file.close();

    std::cout << "Всі чанки оброблено" << std::endl;

    return MD5Utils::contextToString(sharedContext);
}