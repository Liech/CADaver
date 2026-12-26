#pragma once

#include "Core/Execution/Command.h"
#include "Workspace/Preferences/SVOPreferences.h"

// Command to update SVO LOD visualization preferences.
class UpdateSVOPreferencesCommand : public Command
{
  public:
    UpdateSVOPreferencesCommand();
    virtual ~UpdateSVOPreferencesCommand();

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

  private:
    Polyglot::Node preferencesData;
    SVOPreferences previousPreferences;
    SVOPreferences newPreferences;
};
