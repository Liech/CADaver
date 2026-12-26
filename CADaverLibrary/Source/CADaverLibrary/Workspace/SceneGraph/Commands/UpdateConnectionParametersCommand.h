#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <vector>

// Command to update the parent and child parameters of an existing PortConnection.
class UpdateConnectionParametersCommand : public Command
{
  public:
    UpdateConnectionParametersCommand();
    virtual ~UpdateConnectionParametersCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;
    virtual bool        isReadOnly() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

    virtual bool   isUndoable() const override;
    virtual void   undo(Database& database) override;
    virtual void   redo(Database& database) override;
    virtual size_t getUndoSize() const override;

    virtual bool isMergeable() const override;
    virtual bool merge(const Command& other) override;

  private:
    CADacomb::GUID      connection;
    CADacomb::GUID      childNode;
    std::vector<double> parentParameters;
    std::vector<double> childParameters;
    std::vector<double> previousParentParameters;
    std::vector<double> previousChildParameters;
};
