#pragma once

#include "Core/Execution/Command.h"

// Command to query the current Sparse Voxel Octree (SVO) preferences.
class GetSVOPreferencesCommand : public Command
{
  public:
    GetSVOPreferencesCommand();
    virtual ~GetSVOPreferencesCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;
    virtual bool        isReadOnly() const override;

    virtual Polyglot::Node execute(Database& database) override;
};
