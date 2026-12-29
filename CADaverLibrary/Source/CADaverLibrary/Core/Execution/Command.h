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

    virtual std::vector<AssetAccessRequest> getRequiredAssets(const Database& database) const;

    virtual void setInput(const Polyglot::Node& node);
    virtual void execute(Database& database) = 0;

    virtual bool   isUndoable() const;
    virtual void   undo(Database& database);
    virtual void   redo(Database& database);
    virtual size_t getUndoSize() const;

    virtual bool isMergeable() const;
    virtual bool merge(const Command& other);

    const CADacomb::GUID& getMergeGuid() const;
    void                  setMergeGuid(const CADacomb::GUID& guid);

  private:
    CADacomb::GUID mergeGuid;
};
