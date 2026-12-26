#pragma once

#include "Core/Execution/Command.h"

// Returns a complete, asset-agnostic ProjectSnapshot (root ports, assets, connections, selection, visibility, and current time) in a single roundtrip.
class GetProjectSnapshotCommand : public Command
{
  public:
    GetProjectSnapshotCommand();
    virtual ~GetProjectSnapshotCommand();

    std::string getType() const override;
    int         getVersion() const override;
    std::string getDescription() const override;
    bool        isReadOnly() const override;

    void           setInput(const Polyglot::Node& input) override;
    Polyglot::Node execute(Database& database) override;
};
