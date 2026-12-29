#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Reads local files into memory in chunks with CADacomb::ProgressBar reporting and cancellation support.
class FileReader
{
  public:
    FileReader();
    virtual ~FileReader();

    static std::vector<uint8_t> readBytes(const std::string& filePath);
};
