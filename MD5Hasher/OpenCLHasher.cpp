#ifdef USE_OPENCL
#include "OpenCLHasher.h"
#include "MD5Utils.h"
#include <iostream>
#include <fstream>

OpenCLHasher::OpenCLHasher(cl_device_id dev, const std::string& name)
    : device(dev), context(nullptr), queue(nullptr), deviceName(name) {

    cl_int err;
    context = clCreateContext(NULL, 1, &device, NULL, NULL, &err);
    if (err == CL_SUCCESS) {
        queue = clCreateCommandQueue(context, device, 0, &err);
    }
}

OpenCLHasher::~OpenCLHasher() {
    if (queue) clReleaseCommandQueue(queue);
    if (context) clReleaseContext(context);
}

std::string OpenCLHasher::calculateFromMemory(const std::vector<uint8_t>& data) {
    std::cout << "Обчислення MD5 на OpenCL пристрої: " << deviceName << std::endl;
    std::cout << "Варіант 1: Обчислення для файлу завантаженого в пам'ять" << std::endl;
    std::cout << "Розмір даних: " << data.size() << " байт ("
        << (data.size() / 1024.0 / 1024.0) << " МБ)" << std::endl;
    std::cout << "Примітка: MD5 - послідовний алгоритм, обчислюється на CPU" << std::endl << std::endl;

    std::vector<uint8_t> paddedData = MD5Utils::padData(data);
    size_t numBlocks = paddedData.size() / 64;

    std::cout << "Кількість блоків: " << numBlocks << std::endl;

    MD5Context ctx;
    for (size_t i = 0; i < numBlocks; i++) {
        MD5Utils::processBlock(paddedData.data() + i * 64, ctx);
    }

    return MD5Utils::contextToString(ctx);
}

std::string OpenCLHasher::calculateFromFile(const std::string& filename) {
    std::cout << "Обчислення MD5 на OpenCL пристрої: " << deviceName << std::endl;
    std::cout << "Варіант 2: Читання файлу чанками по 4МБ" << std::endl;
    std::cout << "Примітка: MD5 - послідовний алгоритм, обчислюється на CPU" << std::endl << std::endl;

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

    MD5Context ctx;

    std::cout << "Обробка чанків:" << std::endl;

    for (size_t i = 0; i < numChunks; i++) {
        size_t chunkSize = (i == numChunks - 1) ? (fileSize - i * CHUNK_SIZE) : CHUNK_SIZE;

        std::vector<uint8_t> buffer(chunkSize);
        file.read((char*)buffer.data(), chunkSize);

        std::cout << "  Чанк #" << (i + 1) << " (" << chunkSize << " байт)" << std::endl;

        MD5Utils::updateContext(ctx, buffer.data(), chunkSize);
    }

    std::cout << std::endl << "Створення фінального блоку..." << std::endl;
    MD5Utils::finalize(ctx);

    file.close();

    std::cout << "Всі чанки оброблено" << std::endl;

    return MD5Utils::contextToString(ctx);
}

std::vector<OpenCLHasher*> OpenCLHasher::getAvailableDevices() {
    std::vector<OpenCLHasher*> devices;

    cl_uint numPlatforms;
    if (clGetPlatformIDs(0, NULL, &numPlatforms) != CL_SUCCESS || numPlatforms == 0) {
        return devices;
    }

    std::vector<cl_platform_id> platforms(numPlatforms);
    clGetPlatformIDs(numPlatforms, platforms.data(), NULL);

    for (auto platform : platforms) {
        cl_uint numDevices;
        if (clGetDeviceIDs(platform, CL_DEVICE_TYPE_ALL, 0, NULL, &numDevices) != CL_SUCCESS) {
            continue;
        }

        std::vector<cl_device_id> devs(numDevices);
        clGetDeviceIDs(platform, CL_DEVICE_TYPE_ALL, numDevices, devs.data(), NULL);

        for (auto dev : devs) {
            char deviceName[256];
            clGetDeviceInfo(dev, CL_DEVICE_NAME, sizeof(deviceName), deviceName, NULL);

            cl_device_type deviceType;
            clGetDeviceInfo(dev, CL_DEVICE_TYPE, sizeof(deviceType), &deviceType, NULL);

            std::string fullName = std::string(deviceName);
            if (deviceType == CL_DEVICE_TYPE_CPU) fullName += " (OpenCL CPU)";
            else if (deviceType == CL_DEVICE_TYPE_GPU) fullName += " (OpenCL GPU)";

            devices.push_back(new OpenCLHasher(dev, fullName));
        }
    }

    return devices;
}
#endif