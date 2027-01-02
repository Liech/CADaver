#include "Windows/App/Preferences/RenderPreferencesTab.h"

#include "CADaverClient/Workspace/Preferences/RenderPreferences.h"
#include "CADaverClient/Workspace/Workspace.h"

#include <imgui.h>

RenderPreferencesTab::RenderPreferencesTab() {}

RenderPreferencesTab::~RenderPreferencesTab() {}

std::string RenderPreferencesTab::getTitle() const
{
    return "Render";
}

std::string RenderPreferencesTab::getDescription() const
{
    return "Preference Tab: Render\n"
           "Purpose: Configure 3D viewport rendering options, including mesh color, wireframe mode (Off, Overlay, Only), wireframe color, and backface culling modes.";
}

bool RenderPreferencesTab::render(Workspace& workspace)
{
    RenderPreferences& preferences = workspace.getPreferences().getRenderPreferences();
    bool               modified    = false;

    ImGui::Text("Mesh Display");
    ImGui::Separator();
    ImGui::Spacing();

    glm::vec3 mColor = preferences.getMeshColor();
    if (ImGui::ColorEdit3("Mesh Color", &mColor[0]))
    {
        preferences.setMeshColor(mColor);
        modified = true;
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::Text("Wireframe");
    ImGui::Separator();
    ImGui::Spacing();

    const char* wireframeModes[] = { "Off", "Overlay", "Only" };
    int         currentMode      = preferences.getWireframeMode();
    if (ImGui::Combo("Wireframe Mode", &currentMode, wireframeModes, 3))
    {
        preferences.setWireframeMode(currentMode);
        modified = true;
    }

    glm::vec3 wColor = preferences.getWireframeColor();
    if (ImGui::ColorEdit3("Wireframe Color", &wColor[0]))
    {
        preferences.setWireframeColor(wColor);
        modified = true;
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::Text("Geometry Culling");
    ImGui::Separator();
    ImGui::Spacing();

    const char* cullModes[] = { "None", "Front", "Back" };
    int         currentCull = preferences.getCullMode();
    if (ImGui::Combo("Cull Mode", &currentCull, cullModes, 3))
    {
        preferences.setCullMode(currentCull);
        modified = true;
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::Text("Selection");
    ImGui::Separator();
    ImGui::Spacing();

    glm::vec3 selColor = preferences.getSelectionOutlineColor();
    if (ImGui::ColorEdit3("Selection Outline Color", &selColor[0]))
    {
        preferences.setSelectionOutlineColor(selColor);
        modified = true;
    }

    return modified;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("RenderPreferencesTab/GetTitle")
{
    RenderPreferencesTab tab;
    CHECK(tab.getTitle() == "Render");
}
#endif
