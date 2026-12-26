#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/Command.h"

class GetCurveSdfCommand : public Command
{
  public:
    GetCurveSdfCommand();
    virtual ~GetCurveSdfCommand();

    std::string getType() const override;
    int         getVersion() const override;
    std::string getDescription() const override;
    bool        isReadOnly() const override;

    void           setInput(const Polyglot::Node& input) override;
    Polyglot::Node execute(Database& database) override;

  private:
    CADacomb::GUID assetGuid;
};
