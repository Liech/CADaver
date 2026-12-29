#pragma once

#include "Windows/App/Preferences/PreferenceTab.h"

class UIPreferences;

// Tab for configuring user interface scale, color theme, and viewport background color.
class UIPreferencesTab final : public PreferenceTab
{
  public:
    UIPreferencesTab();
    virtual ~UIPreferencesTab();

    std::string getTitle() const override;
    std::string getDescription() const override;
    bool        render(Workspace& workspace) override;

    static void apply(const UIPreferences& preferences);
};
