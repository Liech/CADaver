#pragma once

#include <string>

class Project;

// Retrieves full documentation text for commands, concepts, assets, and notes directly from a Project.
class DocumentationLookup final
{
  public:
    DocumentationLookup();
    virtual ~DocumentationLookup();

    static bool lookup(const Project& project, const std::string& category, const std::string& name, std::string& outContent, std::string& outError);
};
