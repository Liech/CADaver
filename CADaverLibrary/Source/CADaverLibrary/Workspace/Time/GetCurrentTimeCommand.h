#pragma once

#include "Core/Execution/Command.h"

// Query command returning the current project time.
class GetCurrentTimeCommand : public Command
{
  public:
    GetCurrentTimeCommand();
    virtual ~GetCurrentTimeCommand();

    std::string getType() const override;
    int         getVersion() const override;
    std::string getDescription() const override;
    bool        isReadOnly() const override;

    Polyglot::Node execute(Database& database) override;
};
