#include "Windows/ProjectExplorer/Cards/Resource/FaceValuesAssetCard.h"

#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/AssetDetailQuery.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"

#include "Windows/Conversion/Cad/ConvertClusteringToCadWindow.h"
#include "Windows/ProjectExplorer/CardTextFormatter.h"
#include "Windows/Windows.h"
#include <cstdio>

#include <imgui.h>
#include <memory>
#include <nlohmann/json.hpp>

FaceValuesAssetCard::FaceValuesAssetCard(const CADacomb::GUID& assetGuid, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
  : AssetCard(assetGuid, gatedDatabase, snapshot)
{
}

FaceValuesAssetCard::~FaceValuesAssetCard() {}

void FaceValuesAssetCard::renderContextMenuItems(GatedDatabase& gatedDatabase, Windows& windows) const
{
    std::string    nodeIdStr = getId().toString();
    nlohmann::json connsRes  = gatedDatabase
                                 .execute({
                                   {    "type", "GetNodeConnections" },
                                   { "version",                    1 },
                                   {    "node",            nodeIdStr }
    })
                                 .toJson();

    CADacomb::GUID parentTriangulation;
    for (const nlohmann::json& conn : connsRes.at("connections"))
    {
        if (conn.at("Mode").get<std::string>() == "Link" && conn.at("ChildNodeId").get<std::string>() == nodeIdStr)
        {
            parentTriangulation = CADacomb::GUID(conn.at("ParentNodeId").get<std::string>());
            break;
        }
    }

    if (parentTriangulation.isEmpty())
    {
        return;
    }

    if (ImGui::MenuItem("Convert to CAD..."))
    {
        windows.open("ConvertClusteringToCad");
        auto window = std::dynamic_pointer_cast<ConvertClusteringToCadWindow>(windows.get("ConvertClusteringToCad"));
        if (window)
        {
            window->setTargetAsset(parentTriangulation);
        }
    }

    if (ImGui::MenuItem("Split Clusters to Assets"))
    {
        gatedDatabase.executeAsync({
          {          "type",        "SplitClustersToAssets" },
          {       "version",                              1 },
          {     "assetGuid", parentTriangulation.toString() },
          { "componentGuid",             getId().toString() },
          {  "deleteOrigin",                          false }
        });
    }

    ImGui::Separator();
}

void FaceValuesAssetCard::onDoubleClick(GatedDatabase&, Windows&) const {}

std::string FaceValuesAssetCard::getIcon() const
{
    return "FaceValuesResource";
}

void FaceValuesAssetCard::renderCustomBody()
{
    std::optional<AssetSnapshot> assetSnap = getSnapshot().findAsset(getId());
    if (!assetSnap.has_value())
    {
        return;
    }

    AssetDetailQuery details = assetSnap->getDetails();
    if (!details.isSuccess())
    {
        return;
    }

    const Polyglot::Node& data       = details.getData();
    size_t                faceCount  = data.contains("faceCount") ? data["faceCount"].asSize() : 0;
    size_t                valueCount = data.contains("valueCount") ? data["valueCount"].asSize() : 0;
    ImGui::TextDisabled("for %s faces | %s values", CardTextFormatter::formatCount(faceCount).c_str(), CardTextFormatter::formatCount(valueCount).c_str());
}
