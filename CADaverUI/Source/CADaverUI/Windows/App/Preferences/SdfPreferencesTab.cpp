#include "Windows/App/Preferences/SdfPreferencesTab.h"

#include "CADaverClient/Workspace/Preferences/SdfPreferences.h"
#include "CADaverClient/Workspace/Workspace.h"

#include <imgui.h>

SdfPreferencesTab::SdfPreferencesTab() {}

SdfPreferencesTab::~SdfPreferencesTab() {}

std::string SdfPreferencesTab::getTitle() const
{
    return "SDF";
}

std::string SdfPreferencesTab::getDescription() const
{
    return "Preference Tab: SDF\n"
           "Purpose: Configures GPU sphere-tracing and shading parameters (max steps, hit epsilon, step scale, normal epsilon, ambient strength) for SdfResource rendering.";
}

bool SdfPreferencesTab::render(Workspace& workspace)
{
    SdfPreferences& sdfPrefs = workspace.getPreferences().getSdfPreferences();

    bool changed = false;

    int maxSteps = sdfPrefs.getMaxSteps();
    if (ImGui::SliderInt("Max Steps", &maxSteps, 16, 1024))
    {
        sdfPrefs.setMaxSteps(maxSteps);
        changed = true;
    }

    float hitEpsilon = static_cast<float>(sdfPrefs.getHitEpsilon());
    if (ImGui::DragFloat("Hit Epsilon", &hitEpsilon, 0.00005f, 0.00001f, 0.05f, "%.5f"))
    {
        sdfPrefs.setHitEpsilon(static_cast<double>(hitEpsilon));
        changed = true;
    }

    float stepScale = static_cast<float>(sdfPrefs.getStepScale());
    if (ImGui::SliderFloat("Step Scale", &stepScale, 0.1f, 1.0f, "%.2f"))
    {
        sdfPrefs.setStepScale(static_cast<double>(stepScale));
        changed = true;
    }

    float normalEpsilon = static_cast<float>(sdfPrefs.getNormalEpsilon());
    if (ImGui::DragFloat("Normal Epsilon", &normalEpsilon, 0.0001f, 0.00005f, 0.05f, "%.5f"))
    {
        sdfPrefs.setNormalEpsilon(static_cast<double>(normalEpsilon));
        changed = true;
    }

    float ambientStrength = static_cast<float>(sdfPrefs.getAmbientStrength());
    if (ImGui::SliderFloat("Ambient Strength", &ambientStrength, 0.0f, 1.0f, "%.2f"))
    {
        sdfPrefs.setAmbientStrength(static_cast<double>(ambientStrength));
        changed = true;
    }

    return changed;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("SdfPreferencesTab/Title")
{
    SdfPreferencesTab tab;
    CHECK(tab.getTitle() == "SDF");
}
#endif
