#pragma once

#include "CADacomb/Util/GUID.h"
#include "Execution/Command.h"

#include <string>

// Reads properties of a JointLimitResource.
class GetJointLimitCommand : public Command
{
  public:
    GetJointLimitCommand();
    virtual ~GetJointLimitCommand();

    std::string    getType() const override;
    int            getVersion() const override;
    std::string    getDescription() const override;
    void           setInput(const Polyglot::Node& input) override;
    nlohmann::json execute(Database& database) override;

  private:
    CADacomb::GUID assetGuid;
};
