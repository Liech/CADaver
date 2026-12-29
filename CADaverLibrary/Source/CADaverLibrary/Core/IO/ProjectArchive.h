#pragma once

#include "Polyglot/Node.h"

#include <cstdint>
#include <vector>

class Database;
class Project;

// Serializes and deserializes full project state to and from a ZipResourceStore archive.
class ProjectArchive final
{
  public:
    ProjectArchive();
    virtual ~ProjectArchive();

    std::vector<uint8_t> saveToBytes(const Database& database) const;
    std::vector<uint8_t> saveToBytes(const Project& project, double currentTime) const;
    void                 loadFromBytes(const std::vector<uint8_t>& bytes, Database& database) const;

    bool save(const Database& database, const Polyglot::Node& destination) const;
    bool save(const Project& project, double currentTime, const Polyglot::Node& destination) const;
    bool load(const Polyglot::Node& source, Database& database) const;
};
