#include "Windows/ProjectExplorer/ProjectWindow.h"

#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Windows/Windows.h"

#include <cstring>
#include <imgui.h>

ProjectWindow::ProjectWindow() {}

ProjectWindow::~ProjectWindow() {}

std::string ProjectWindow::getType() const
{
    return "Project";
}

std::string ProjectWindow::getDescription() const
{
    return "Window: Project\n"
           "Title: Project\n"
           "Purpose: Left-docked card-based SceneGraph explorer displaying the Scene hierarchy, flow-layout port tags, and nested active links.\n\n"
           "Controls:\n"
           "  - Filter: Substring search across asset names and types\n"
           "  - Right-Click Node: Asset-specific actions, Rename, Duplicate, Visibility (single/subtree), Detach, Remove (subtree)\n"
           "  - Click Port Pill: Port-specific creation and computation actions\n\n"
           "Dispatched Commands: GetSceneGraph, GetAssets, GetSelectedAssets, CanConnectPorts, ConnectPorts, DisconnectPorts, RenameAsset, DuplicateAsset, RemoveAsset, SetAssetVisibility, "
           "SelectAsset";
}

float ProjectWindow::getWidth() const
{
    return width;
}

void ProjectWindow::setWidth(float newWidth)
{
    width = newWidth;
}

void ProjectWindow::render()
{
    const ProjectReadView* readView = getReadView();
    if (!isOpen() || !readView)
    {
        return;
    }

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos, ImGuiCond_Always);

    float minWidth = 200.0f;
    float maxWidth = viewport->WorkSize.x * 0.8f;
    ImGui::SetNextWindowSizeConstraints(ImVec2(minWidth, viewport->WorkSize.y), ImVec2(maxWidth, viewport->WorkSize.y));
    ImGui::SetNextWindowSize(ImVec2(width, viewport->WorkSize.y), ImGuiCond_FirstUseEver);

    ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus;

    if (ImGui::Begin("Project", nullptr, windowFlags))
    {
        width = ImGui::GetWindowWidth();
        renderToolbar();
        ImGui::Separator();

        viewModel.refresh(*readView);

        if (ImGui::BeginChild("ProjectExplorerTree", ImVec2(0.0f, 0.0f), false))
        {
            treeRenderer.render(*readView, getGatedDatabase(), getWindows(), viewModel);
        }
        ImGui::EndChild();
    }
    ImGui::End();
}

void ProjectWindow::renderToolbar()
{
    char buffer[256];
    std::strncpy(buffer, filterBuffer.c_str(), sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';

    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::InputTextWithHint("##Filter", "Filter...", buffer, sizeof(buffer)))
    {
        filterBuffer = std::string(buffer);
        treeRenderer.setFilter(filterBuffer);
    }
}
