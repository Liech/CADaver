#pragma once

#include "Windows/App/Preferences/PreferenceTab.h"

// Preference tab for configuring SDF sphere-tracing and shading parameters.
class SdfPreferencesTab final : public PreferenceTab
{
  public:
    SdfPreferencesTab();
    virtual ~SdfPreferencesTab();

    virtual std::string getTitle() const override;
    virtual std::string getDescription() const override;
    virtual bool        render(Workspace& workspace) override;
};
