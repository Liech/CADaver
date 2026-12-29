#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Reads local files into memory in chunks with CADacomb::ProgressBar reporting and cancellation support.
class FileReader final
{
  public:
    FileReader();
    virtual ~FileReader();

    static std::vector<uint8_t> readBytes(const std::string& filePath);
};
