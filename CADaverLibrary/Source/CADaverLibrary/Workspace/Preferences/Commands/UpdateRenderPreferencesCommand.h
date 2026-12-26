#pragma once

#include "Core/Execution/Command.h"
#include "Workspace/Preferences/RenderPreferences.h"

// Command to update render preferences (mesh color, wireframe mode, wireframe color, cull mode).
class UpdateRenderPreferencesCommand : public Command
{
  public:
    UpdateRenderPreferencesCommand();
    virtual ~UpdateRenderPreferencesCommand();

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
    Polyglot::Node    preferencesData;
    RenderPreferences previousPreferences;
    RenderPreferences newPreferences;
};
