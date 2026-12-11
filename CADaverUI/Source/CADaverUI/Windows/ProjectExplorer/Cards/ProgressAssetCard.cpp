#include "Windows/ProjectExplorer/Cards/ProgressAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/Project/ProgressWindow.h"
#include "Windows/Project/TaskNotificationModal.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

ProgressAssetCard::ProgressAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase)
  : AssetCard(assetGuid, gatedDatabase)
{
}

ProgressAssetCard::~ProgressAssetCard() {}

bool ProgressAssetCard::renderContextMenu(GatedDatabase& gatedDatabase, Windows& windows, const SceneGraphNodeItem& node) const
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
        nlohmann::json stateRes      = gatedDatabase
                                         .execute({
                                           {      "type",       "GetTaskState" },
                                           {   "version",                    1 },
                                           { "assetGuid", assetGuid.toString() }
        })
                                         .toJson();
        std::string    operationName = stateRes.value("operationName", node.getName());

        gatedDatabase.execute({
          {      "type",         "CancelTask" },
          {   "version",                    1 },
          { "assetGuid", assetGuid.toString() }
        });

        windows.open("TaskNotification");
        auto modal = std::dynamic_pointer_cast<TaskNotificationModal>(windows.get("TaskNotification"));
        if (modal)
        {
            modal->setMessage("Operation '" + operationName + "' was canceled.");
        }
    }

    return true;
}

void ProgressAssetCard::onDoubleClick(GatedDatabase&, Windows& windows, const SceneGraphNodeItem&) const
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

void ProgressAssetCard::renderCustomBody(GatedDatabase& gatedDatabase, const SceneGraphNodeItem&) const
{
    nlohmann::json stateRes = gatedDatabase
                                .execute({
                                  {      "type",     "GetTaskState" },
                                  {   "version",                  1 },
                                  { "assetGuid", getId().toString() }
    })
                                .toJson();
    float          progress = stateRes.value("progress", 0.0f);

    ImGui::Spacing();
    ImGui::ProgressBar(progress, ImVec2(-1.0f, 14.0f));
}
