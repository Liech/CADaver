#pragma once

#include "Core/Execution/Command.h"
#include "Polyglot/Node.h"

#include <string>

// Loads the full project state from a .zip.cadaver archive path or callback.
class LoadProjectCommand : public Command
{
  public:
    LoadProjectCommand();
    virtual ~LoadProjectCommand();

    virtual std::string    getType() const override;
    virtual int            getVersion() const override;
    virtual std::string    getDescription() const override;
    virtual bool           isReadOnly() const override;
    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

  private:
    Polyglot::Node source;
};
