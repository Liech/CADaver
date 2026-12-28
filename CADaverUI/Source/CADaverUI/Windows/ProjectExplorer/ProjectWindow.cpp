#include "Windows/ProjectExplorer/ProjectWindow.h"

#include "CADaverClient/Workspace/ActiveTaskInfo.h"
#include "CADaverClient/Workspace/TaskRegistry.h"
#include "CADaverClient/Workspace/Workspace.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Windows/App/Project/ProgressWindow.h"
#include "Windows/Windows.h"

#include <cstring>
#include <imgui.h>
#include <vector>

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

        if (Workspace* workspace = getWindows().getWorkspace())
        {
            renderActiveTasks(workspace->getTaskRegistry());
        }

        viewModel.refresh(*readView);

        if (ImGui::BeginChild("ProjectExplorerTree", ImVec2(0.0f, 0.0f), false))
        {
            treeRenderer.render(*readView, getGatedDatabase(), getWindows(), viewModel);
        }
        ImGui::EndChild();
    }
    ImGui::End();
}

void ProjectWindow::renderActiveTasks(TaskRegistry& taskRegistry)
{
    std::vector<ActiveTaskInfo> activeTasks = taskRegistry.getActiveTasks();
    if (activeTasks.empty())
    {
        return;
    }

    for (const ActiveTaskInfo& task : activeTasks)
    {
        std::string taskIdStr = task.taskGuid.toString();

        ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(28, 36, 48, 240));
        ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(90, 145, 220, 220));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 6.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 1.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 6.0f));

        std::string     cardId     = "##ActiveTask_" + taskIdStr;
        ImGuiChildFlags childFlags = ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_Borders;
        if (ImGui::BeginChild(cardId.c_str(), ImVec2(0.0f, 0.0f), childFlags, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
        {
            std::string title = task.displayName.empty() ? task.operationName : task.displayName;
            ImGui::TextUnformatted(title.c_str());

            std::vector<CADacomb::ProgressBarStatus> tiers    = taskRegistry.getProgressTiers(task.taskGuid);
            float                                    progress = taskRegistry.getProgress(task.taskGuid);
            if (!tiers.empty())
            {
                const CADacomb::ProgressBarStatus& rootTier = tiers.front();
                if (rootTier.max > 0)
                {
                    ImGui::TextDisabled("%s (%zu / %zu)", rootTier.message.c_str(), rootTier.current, rootTier.max);
                }
                else if (!rootTier.message.empty())
                {
                    ImGui::TextDisabled("%s", rootTier.message.c_str());
                }
            }
            else
            {
                ImGui::TextDisabled("Working...");
            }

            ImGui::ProgressBar(progress, ImVec2(-1.0f, 14.0f));

            if (ImGui::SmallButton(("Cancel##CancelTask_" + taskIdStr).c_str()))
            {
                taskRegistry.cancel(task.taskGuid);
            }
            ImGui::SameLine();
            if (ImGui::SmallButton(("Details##TaskDetails_" + taskIdStr).c_str()))
            {
                getWindows().open("Progress");
                if (std::shared_ptr<ProgressWindow> progressWin = std::dynamic_pointer_cast<ProgressWindow>(getWindows().get("Progress")))
                {
                    progressWin->setTargetAsset(task.taskGuid);
                }
            }
        }
        ImGui::EndChild();

        ImGui::PopStyleVar(3);
        ImGui::PopStyleColor(2);
    }

    ImGui::Separator();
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
