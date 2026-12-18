#pragma once

#include "Windows/App/Preferences/PreferenceTab.h"

// Tab for configuring mesh display colors, wireframe overlay, and backface culling options.
class RenderPreferencesTab : public PreferenceTab
{
  public:
    RenderPreferencesTab();
    virtual ~RenderPreferencesTab();

    std::string getTitle() const override;
    std::string getDescription() const override;
    bool        render(GatedDatabase& database, Defer& defer) override;
};
