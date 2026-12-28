#include "Windows/App/Project/ProgressWindow.h"

#include "CADaverClient/Workspace/TaskRegistry.h"
#include "CADaverClient/Workspace/Workspace.h"
#include "Windows/Windows.h"

#include <imgui.h>

ProgressWindow::ProgressWindow() {}

ProgressWindow::~ProgressWindow() {}

std::string ProgressWindow::getType() const
{
    return "Progress";
}

std::string ProgressWindow::getDescription() const
{
    return "Window: Progress\n"
           "Title: Progress\n"
           "Purpose: Non-modal window displaying all nested progress bar tiers of a running background task from Workspace::TaskRegistry.\n\n"
           "Parameters:\n"
           "  - Target Asset: Asset GUID whose active background task to monitor";
}

void ProgressWindow::render()
{
    if (!isOpen())
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(460.0f, 240.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("Progress"))
    {
        handleEscapeClose();

        TaskRegistry&  taskRegistry = getWindows().getWorkspace()->getTaskRegistry();
        ActiveTaskInfo taskInfo;
        bool           hasTask = !targetAssetGuid.isEmpty() && (taskRegistry.findTaskForAsset(targetAssetGuid, taskInfo) || taskRegistry.findTask(targetAssetGuid, taskInfo));

        if (!hasTask)
        {
            if (ImGui::Button("Close", ImVec2(120.0f, 0.0f)))
            {
                close();
            }
            ImGui::Separator();
            ImGui::Spacing();
            ImGui::TextDisabled(targetAssetGuid.isEmpty() ? "No progress task selected." : "Task finished or no longer active.");
        }
        else
        {
            if (ImGui::Button("Cancel Task", ImVec2(120.0f, 0.0f)))
            {
                taskRegistry.cancel(taskInfo.taskGuid);
            }
            ImGui::SameLine();
            if (ImGui::Button("Close", ImVec2(120.0f, 0.0f)))
            {
                close();
            }

            ImGui::Spacing();
            ImGui::Text("Operation: %s", taskInfo.operationName.c_str());
            ImGui::Separator();
            ImGui::Spacing();

            std::vector<CADacomb::ProgressBarStatus> tiers = taskRegistry.getProgressTiers(taskInfo.taskGuid);
            if (tiers.empty())
            {
                float progress = taskRegistry.getProgress(taskInfo.taskGuid);
                ImGui::TextDisabled("Waiting for progress...");
                ImGui::ProgressBar(progress, ImVec2(-1.0f, 16.0f));
            }
            else
            {
                for (size_t i = 0; i < tiers.size(); i++)
                {
                    const CADacomb::ProgressBarStatus& tier         = tiers[i];
                    float                              tierProgress = (tier.max > 0) ? (static_cast<float>(tier.current) / static_cast<float>(tier.max)) : 0.0f;

                    if (i > 0)
                    {
                        ImGui::Indent(static_cast<float>(i) * 14.0f);
                    }

                    if (tier.max > 0)
                    {
                        ImGui::Text("%s (%zu / %zu)", tier.message.c_str(), tier.current, tier.max);
                    }
                    else
                    {
                        ImGui::TextUnformatted(tier.message.c_str());
                    }
                    ImGui::ProgressBar(tierProgress, ImVec2(-1.0f, 16.0f));

                    if (i > 0)
                    {
                        ImGui::Unindent(static_cast<float>(i) * 14.0f);
                    }
                }
            }
        }
    }
    ImGui::End();
}

void ProgressWindow::setTargetAsset(const CADacomb::GUID& assetGuid)
{
    targetAssetGuid = assetGuid;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ProgressWindow/TypeAndOpenState")
{
    ProgressWindow window;
    CHECK(window.getType() == "Progress");
    CHECK(!window.isOpen());
    window.open();
    CHECK(window.isOpen());
    window.close();
    CHECK(!window.isOpen());
}
#endif
