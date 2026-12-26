#include "Windows/Asset/Region/BoxRegionEditWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"

#include <glm/glm.hpp>
#include <imgui.h>
#include <nlohmann/json.hpp>
#include <vector>

BoxRegionEditWindow::BoxRegionEditWindow() {}

BoxRegionEditWindow::~BoxRegionEditWindow() {}

std::string BoxRegionEditWindow::getType() const
{
    return "BoxRegionEdit";
}

std::string BoxRegionEditWindow::getDescription() const
{
    return "Window: BoxRegionEdit\n"
           "Title: Box Region Editor\n"
           "Purpose: Interactive editor for creating and updating BoxRegionAsset local min/max bounds (combined with SceneGraph transform for orientable boxes).\n\n"
           "Dispatched Commands: CreateBoxRegion, GetBoxRegion, UpdateBoxRegion";
}

void BoxRegionEditWindow::setTarget(const CADacomb::GUID& targetGuid)
{
    if (currentAssetGuid != targetGuid)
    {
        currentAssetGuid  = targetGuid;
        cachedRevision    = std::numeric_limits<size_t>::max();
        hasUnsavedChanges = false;
        needsSync         = true;
    }
}

void BoxRegionEditWindow::syncFromDatabase()
{
    if (!gatedDatabase || currentAssetGuid.isEmpty())
    {
        return;
    }

    Polyglot::Node infoRes = gatedDatabase->execute({
      {      "type",              "GetAssetInfo" },
      {   "version",                           1 },
      { "assetGuid", currentAssetGuid.toString() }
    });
    if (!infoRes.contains("type") || infoRes["type"].asString() != "GetAssetInfo")
    {
        currentAssetGuid = CADacomb::GUID();
        needsSync        = false;
        return;
    }

    size_t rev = infoRes["revision"].asSize();
    if (!needsSync && rev == cachedRevision)
    {
        return;
    }

    cachedName     = infoRes["assetName"].asString();
    cachedRevision = rev;

    Polyglot::Node boxRes = gatedDatabase->execute({
      {      "type",              "GetBoxRegion" },
      {   "version",                           1 },
      { "assetGuid", currentAssetGuid.toString() }
    });
    if (boxRes.contains("type") && boxRes["type"].asString() == "GetBoxRegion")
    {
        const std::vector<Polyglot::Node>& minArr = boxRes["min"].asArray();
        const std::vector<Polyglot::Node>& maxArr = boxRes["max"].asArray();
        if (minArr.size() >= 3 && maxArr.size() >= 3)
        {
            cachedMin = glm::vec3(static_cast<float>(minArr[0].asDouble()), static_cast<float>(minArr[1].asDouble()), static_cast<float>(minArr[2].asDouble()));
            cachedMax = glm::vec3(static_cast<float>(maxArr[0].asDouble()), static_cast<float>(maxArr[1].asDouble()), static_cast<float>(maxArr[2].asDouble()));
        }
        hasUnsavedChanges = false;
        needsSync         = false;
    }
}

void BoxRegionEditWindow::commitBounds()
{
    if (!gatedDatabase || !defer || currentAssetGuid.isEmpty())
    {
        return;
    }

    CADacomb::GUID guidToUpdate = currentAssetGuid;
    glm::vec3      minToSave    = glm::min(cachedMin, cachedMax);
    glm::vec3      maxToSave    = glm::max(cachedMin, cachedMax);
    cachedMin                   = minToSave;
    cachedMax                   = maxToSave;
    hasUnsavedChanges           = false;

    defer->defer(
      [this, guidToUpdate, minToSave, maxToSave]()
      {
          gatedDatabase->execute({
            {      "type", "UpdateBoxRegion" },
            {   "version",                 1 },
            { "assetGuid", guidToUpdate.toString() },
            {       "min", std::vector<Polyglot::Node>{ static_cast<double>(minToSave.x), static_cast<double>(minToSave.y), static_cast<double>(minToSave.z) } },
            {       "max", std::vector<Polyglot::Node>{ static_cast<double>(maxToSave.x), static_cast<double>(maxToSave.y), static_cast<double>(maxToSave.z) } }
          });
      });
}

void BoxRegionEditWindow::createDefaultBoxRegion()
{
    if (!gatedDatabase || !defer)
    {
        return;
    }

    defer->defer(
      [this]()
      {
          nlohmann::json res = gatedDatabase
                                 ->execute({
                                   {    "type", "CreateBoxRegion" },
                                   { "version",                 1 },
                                   {    "name",      "BoxRegion" },
                                   {     "min", std::vector<Polyglot::Node>{ -1.0, -1.0, -1.0 } },
                                   {     "max", std::vector<Polyglot::Node>{ 1.0, 1.0, 1.0 } }
          })
                                 .toJson();
          if (res.value("type", std::string()) == "CreateBoxRegion" && res.contains("asset"))
          {
              currentAssetGuid = CADacomb::GUID(res.at("asset").get<std::string>());
              cachedRevision   = std::numeric_limits<size_t>::max();
              needsSync        = true;
          }
      });
}

void BoxRegionEditWindow::render()
{
    if (!openState || !gatedDatabase || !defer)
    {
        return;
    }

    syncFromDatabase();

    ImGui::SetNextWindowSize(ImVec2(380.0f, 230.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Box Region Editor", &openState))
    {
        handleEscapeClose();

        if (currentAssetGuid.isEmpty())
        {
            ImGui::TextDisabled("No BoxRegionAsset selected.");
            if (ImGui::Button("Create New Box Region"))
            {
                createDefaultBoxRegion();
            }
            ImGui::End();
            return;
        }

        ImGui::Text("Asset: %s", cachedName.c_str());
        ImGui::Separator();

        float minVal[3] = { cachedMin.x, cachedMin.y, cachedMin.z };
        float maxVal[3] = { cachedMax.x, cachedMax.y, cachedMax.z };
        bool  changed   = false;

        if (ImGui::DragFloat3("Local Min", minVal, 0.05f, -100000.0f, 100000.0f, "%.3f"))
        {
            cachedMin = glm::vec3(minVal[0], minVal[1], minVal[2]);
            changed   = true;
        }

        if (ImGui::DragFloat3("Local Max", maxVal, 0.05f, -100000.0f, 100000.0f, "%.3f"))
        {
            cachedMax = glm::vec3(maxVal[0], maxVal[1], maxVal[2]);
            changed   = true;
        }

        glm::vec3 sizeVal = cachedMax - cachedMin;
        float     sz[3]   = { sizeVal.x, sizeVal.y, sizeVal.z };
        if (ImGui::DragFloat3("Size", sz, 0.05f, 0.001f, 100000.0f, "%.3f"))
        {
            glm::vec3 center = 0.5f * (cachedMin + cachedMax);
            glm::vec3 half   = 0.5f * glm::max(glm::vec3(sz[0], sz[1], sz[2]), glm::vec3(0.001f));
            cachedMin        = center - half;
            cachedMax        = center + half;
            changed          = true;
        }

        if (changed)
        {
            hasUnsavedChanges = true;
            if (autoApply)
            {
                commitBounds();
            }
        }

        ImGui::Checkbox("Auto-apply", &autoApply);
        if (!autoApply)
        {
            ImGui::SameLine();
            ImGui::BeginDisabled(!hasUnsavedChanges);
            if (ImGui::Button("Apply"))
            {
                commitBounds();
            }
            ImGui::EndDisabled();
        }
    }
    ImGui::End();
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("BoxRegionEditWindow/TypeAndDescription")
{
    BoxRegionEditWindow window;
    CHECK(window.getType() == "BoxRegionEdit");
    CHECK(window.getDescription().find("UpdateBoxRegion") != std::string::npos);
}
#endif
