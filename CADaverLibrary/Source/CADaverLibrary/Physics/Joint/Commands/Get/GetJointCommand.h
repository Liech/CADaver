#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

#include <string>

// Reads properties of a JointAsset.
class GetJointCommand : public Command
{
  public:
    GetJointCommand();
    virtual ~GetJointCommand();

    std::string    getType() const override;
    int            getVersion() const override;
    std::string    getDescription() const override;
    bool           isReadOnly() const override;
    void           setInput(const Polyglot::Node& input) override;
    Polyglot::Node execute(Database& database) override;

  private:
    CADacomb::GUID assetGuid;
};
