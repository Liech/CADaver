#pragma once

#include "Core/Execution/Command.h"

#include <string>

// Command to execute coarse, token- and fuzzy-based search across commands, concepts, and assets.
class SearchCommand : public Command
{
  public:
    SearchCommand();
    virtual ~SearchCommand();

    virtual std::string getType() const override;
    virtual int         getVersion() const override;
    virtual std::string getDescription() const override;
    virtual bool        isReadOnly() const override;

    virtual void           setInput(const Polyglot::Node& node) override;
    virtual Polyglot::Node execute(Database& database) override;

  private:
    std::string query;
    std::string category;
    int         maxResults;
};
