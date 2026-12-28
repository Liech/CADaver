#include "Windows/App/Preferences/SVOPreferencesTab.h"

#include "CADaverClient/Workspace/Preferences/SVOPreferences.h"
#include "CADaverClient/Workspace/Workspace.h"

#include <cstdio>
#include <imgui.h>

SVOPreferencesTab::SVOPreferencesTab() {}

SVOPreferencesTab::~SVOPreferencesTab() {}

std::string SVOPreferencesTab::getTitle() const
{
    return "SVO";
}

std::string SVOPreferencesTab::getDescription() const
{
    return "Preference Tab: SVO\n"
           "Purpose: Configure GPU sparse voxel octree (SVO) raycasting mode, pixel LOD scale, and maximum tree depth.";
}

bool SVOPreferencesTab::render(Workspace& workspace)
{
    SVOPreferences& preferences = workspace.getPreferences().getSVOPreferences();
    bool            modified    = false;

    ImGui::Text("SVO Renderer");
    ImGui::Separator();
    ImGui::Spacing();

    const char* renderModes[] = { "GPU Raycast (SVO)", "GPU Raycast (Tetra Wobble)" };
    int         renderMode    = preferences.getRenderMode();
    if (ImGui::Combo("Render Mode", &renderMode, renderModes, 2))
    {
        preferences.setRenderMode(renderMode);
        modified = true;
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::Text("Raycast LOD");
    ImGui::Separator();
    ImGui::Spacing();

    float minPix = static_cast<float>(preferences.getMinPixelSize());
    if (ImGui::SliderFloat("Pixel LOD Scale", &minPix, 0.25f, 10.0f, "%.2f px"))
    {
        preferences.setMinPixelSize(static_cast<double>(minPix));
        modified = true;
    }

    int  maxDepth = preferences.getMaxDepth();
    char depthDisplay[32];
    if (maxDepth < 0)
    {
        snprintf(depthDisplay, sizeof(depthDisplay), "Unlimited");
    }
    else
    {
        snprintf(depthDisplay, sizeof(depthDisplay), "%d", maxDepth);
    }
    if (ImGui::SliderInt("Max Tree Depth", &maxDepth, -1, 16, depthDisplay))
    {
        preferences.setMaxDepth(maxDepth);
        modified = true;
    }

    if (ImGui::Button("Reload GPU Buffer"))
    {
        preferences.requestRebuild();
        modified = true;
    }

    return modified;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("SVOPreferencesTab/GetTitle")
{
    SVOPreferencesTab tab;
    CHECK(tab.getTitle() == "SVO");
}
#endif
