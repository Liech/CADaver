#pragma once

#include <string>

class Workspace;

// Abstract base class representing a single tab within PreferencesWindow.
class PreferenceTab
{
  public:
    PreferenceTab();
    virtual ~PreferenceTab();

    virtual std::string getTitle() const             = 0;
    virtual std::string getDescription() const       = 0;
    virtual bool        render(Workspace& workspace) = 0;
};
