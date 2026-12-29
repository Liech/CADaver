#include "CADaverClient/IO/FileReader.h"

#include "CADacomb/Core/Util/ProgressBar.h"

#include <filesystem>
#include <fstream>
#include <stdexcept>

FileReader::FileReader() {}

FileReader::~FileReader() {}

std::vector<uint8_t> FileReader::readBytes(const std::string& filePath)
{
    std::ifstream stream(filePath, std::ios::binary | std::ios::ate);
    if (!stream.is_open())
    {
        throw std::runtime_error("Failed to open file for reading: " + filePath);
    }

    const std::streamsize rawSize = stream.tellg();
    if (rawSize < 0)
    {
        throw std::runtime_error("Failed to determine file size: " + filePath);
    }

    const size_t          totalSize = static_cast<size_t>(rawSize);
    const std::string     label     = "Reading " + std::filesystem::path(filePath).filename().string();
    CADacomb::ProgressBar bar(totalSize > 0 ? totalSize : 1u, label);

    std::vector<uint8_t> result;
    result.reserve(totalSize);

    stream.seekg(0, std::ios::beg);
    constexpr size_t  chunkSize = 1024u * 1024u;
    std::vector<char> buffer(chunkSize);
    size_t            remaining = totalSize;

    while (remaining > 0)
    {
        if (bar.isCanceled())
        {
            return {};
        }

        const size_t toRead = remaining < chunkSize ? remaining : chunkSize;
        stream.read(buffer.data(), static_cast<std::streamsize>(toRead));
        const std::streamsize bytesRead = stream.gcount();
        if (bytesRead <= 0)
        {
            throw std::runtime_error("Failed while reading file: " + filePath);
        }

        for (std::streamsize i = 0; i < bytesRead; i++)
        {
            result.push_back(static_cast<uint8_t>(buffer[static_cast<size_t>(i)]));
        }
        remaining -= static_cast<size_t>(bytesRead);
        bar.addProgress(static_cast<size_t>(bytesRead));
    }

    if (totalSize == 0)
    {
        bar.addProgress(1u);
    }

    return result;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("FileReader/ReadsFileBytesAndThrowsOnMissing")
{
    const std::filesystem::path tempPath = std::filesystem::temp_directory_path() / "cadaver_file_reader_test.bin";
    const std::vector<uint8_t>  expected = { 0x01, 0x02, 0x7F, 0x80, 0xFF };
    {
        std::ofstream out(tempPath, std::ios::binary | std::ios::trunc);
        for (uint8_t byte : expected)
        {
            out.put(static_cast<char>(byte));
        }
    }

    const std::vector<uint8_t> actual = FileReader::readBytes(tempPath.string());
    std::filesystem::remove(tempPath);

    CHECK(actual == expected);
    CHECK_THROWS_AS(FileReader::readBytes(tempPath.string()), std::runtime_error);
}
#endif
