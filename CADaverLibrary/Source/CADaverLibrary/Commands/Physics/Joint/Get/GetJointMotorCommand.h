#pragma once

#include "CADacomb/Util/GUID.h"
#include "Execution/Command.h"

#include <string>

// Reads properties of a JointMotorResource.
class GetJointMotorCommand : public Command
{
  public:
    GetJointMotorCommand();
    virtual ~GetJointMotorCommand();

    std::string    getType() const override;
    int            getVersion() const override;
    std::string    getDescription() const override;
    void           setInput(const Polyglot::Node& input) override;
    nlohmann::json execute(Database& database) override;

  private:
    CADacomb::GUID assetGuid;
};
