#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/AssetAccessRequest.h"
#include "Polyglot/Node.h"

#include <cstddef>
#include <map>
#include <string>
#include <vector>

class Database;

// Abstract base class for all gated database commands.
class Command
{
  public:
    Command();
    virtual ~Command();

    virtual std::string getType() const        = 0;
    virtual int         getVersion() const     = 0;
    virtual std::string getDescription() const = 0;
    virtual bool        isReadOnly() const     = 0;

    virtual std::vector<AssetAccessRequest> getRequiredAssets(const Database& database) const;

    virtual void           setInput(const Polyglot::Node& node);
    virtual Polyglot::Node execute(Database& database) = 0;

    virtual bool   isUndoable() const;
    virtual void   undo(Database& database);
    virtual void   redo(Database& database);
    virtual size_t getUndoSize() const;

    virtual bool isMergeable() const;
    virtual bool merge(const Command& other);

    const CADacomb::GUID& getMergeGuid() const;
    void                  setMergeGuid(const CADacomb::GUID& guid);

  protected:
    Polyglot::Node createResponse(const Polyglot::Node& payload = Polyglot::Node(std::map<std::string, Polyglot::Node>{})) const;
    Polyglot::Node createErrorResponse(const std::string& errorType, const std::string& message) const;

  private:
    CADacomb::GUID mergeGuid;
};
