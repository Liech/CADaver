#include "Windows/ProjectExplorer/Cards/ProgressAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/Project/ProgressWindow.h"
#include "Windows/Project/TaskNotificationModal.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

ProgressAssetCard::ProgressAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

ProgressAssetCard::~ProgressAssetCard() {}

bool ProgressAssetCard::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows) const
{
    const CADacomb::GUID& assetGuid = getId();

    if (ImGui::MenuItem("Show Progress..."))
    {
        windows.open("Progress");
        auto window = std::dynamic_pointer_cast<ProgressWindow>(windows.get("Progress"));
        if (window)
        {
            window->setTargetAsset(assetGuid);
        }
    }

    if (ImGui::MenuItem("Cancel"))
    {
        std::string    resolvedTaskGuid;
        std::string    operationName = getName();
        Polyglot::Node activeRes     = gatedDatabase.execute({
          {    "type", "GetActiveTasks" },
          { "version",                1 }
        });
        if (activeRes.contains("tasks") && activeRes["tasks"].isArray())
        {
            for (const Polyglot::Node& task : activeRes["tasks"].asArray())
            {
                if (task.contains("assetGuid") && task["assetGuid"].asString() == assetGuid.toString())
                {
                    if (task.contains("taskGuid"))
                    {
                        resolvedTaskGuid = task["taskGuid"].asString();
                    }
                    if (task.contains("operationName"))
                    {
                        operationName = task["operationName"].asString();
                    }
                    break;
                }
            }
        }

        if (!resolvedTaskGuid.empty())
        {
            gatedDatabase.execute({
              {     "type",     "CancelTask" },
              {  "version",                1 },
              { "taskGuid", resolvedTaskGuid }
            });
        }

        windows.open("TaskNotification");
        auto modal = std::dynamic_pointer_cast<TaskNotificationModal>(windows.get("TaskNotification"));
        if (modal)
        {
            modal->setMessage("Operation '" + operationName + "' was canceled.");
        }
    }

    return true;
}

void ProgressAssetCard::onDoubleClick(GatedDatabase&, Windows& windows) const
{
    windows.open("Progress");
    auto window = std::dynamic_pointer_cast<ProgressWindow>(windows.get("Progress"));
    if (window)
    {
        window->setTargetAsset(getId());
    }
}

std::string ProgressAssetCard::getIcon() const
{
    return "Progress";
}

bool ProgressAssetCard::canHide() const
{
    return false;
}

void ProgressAssetCard::renderCustomBody()
{
    float          progress  = 0.0f;
    Polyglot::Node activeRes = getGatedDatabase().execute({
      {    "type", "GetActiveTasks" },
      { "version",                1 }
    });
    if (activeRes.contains("tasks") && activeRes["tasks"].isArray())
    {
        for (const Polyglot::Node& task : activeRes["tasks"].asArray())
        {
            if (task.contains("assetGuid") && task["assetGuid"].asString() == getId().toString())
            {
                if (task.contains("progress"))
                {
                    progress = task["progress"].asFloat();
                }
                break;
            }
        }
    }

    ImGui::Spacing();
    ImGui::ProgressBar(progress, ImVec2(-1.0f, 14.0f));
}
