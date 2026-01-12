#ifndef OPENCL_HASHER_H
#define OPENCL_HASHER_H

#include "MD5Hasher.h"

#ifdef USE_OPENCL
#define CL_TARGET_OPENCL_VERSION 120
#include <CL/cl.h>

class OpenCLHasher : public MD5Hasher {
public:
    OpenCLHasher(cl_device_id device, const std::string& deviceName);
    ~OpenCLHasher();

    std::string calculateFromMemory(const std::vector<uint8_t>& data) override;
    std::string calculateFromFile(const std::string& filename) override;
    std::string getName() const override { return deviceName; }

    static std::vector<OpenCLHasher*> getAvailableDevices();

private:
    cl_device_id device;
    cl_context context;
    cl_command_queue queue;
    std::string deviceName;
};

#endif
#endif