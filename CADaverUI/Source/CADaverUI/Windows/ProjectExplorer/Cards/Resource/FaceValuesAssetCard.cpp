#include "Windows/ProjectExplorer/Cards/Resource/FaceValuesAssetCard.h"

#include "Execution/GatedDatabase.h"
#include "Windows/Conversion/Cad/ConvertClusteringToCadWindow.h"
#include "Windows/ProjectExplorer/CardTextFormatter.h"
#include "Windows/Windows.h"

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
    nlohmann::json res = getGatedDatabase()
                           .execute({
                             {      "type",     "GetAssetInfo" },
                             {   "version",                  1 },
                             { "assetGuid", getId().toString() }
    })
                           .toJson();
    if (res.value("type", std::string()) != "GetAssetInfo")
    {
        return;
    }

    size_t faceCount  = res.value("faceCount", static_cast<size_t>(0));
    size_t valueCount = res.value("valueCount", static_cast<size_t>(0));
    ImGui::TextDisabled("for %s faces | %s values", CardTextFormatter::formatCount(faceCount).c_str(), CardTextFormatter::formatCount(valueCount).c_str());
}
