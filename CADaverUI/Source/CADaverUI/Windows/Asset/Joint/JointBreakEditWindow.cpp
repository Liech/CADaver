#include "Windows/Asset/Joint/JointBreakEditWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"

#include <imgui.h>
#include <vector>

JointBreakEditWindow::JointBreakEditWindow() {}

JointBreakEditWindow::~JointBreakEditWindow() {}

std::string JointBreakEditWindow::getType() const
{
    return "JointBreakEdit";
}

std::string JointBreakEditWindow::getDescription() const
{
    return "Window: JointBreakEdit\nTitle: Joint Break\nPurpose: Dialog for editing break force and torque thresholds on a JointBreakResource.\n"
           "Dispatched Commands: CreateJointBreak, GetJointBreak, UpdateJointBreak, RemoveAsset";
}

void JointBreakEditWindow::setTarget(const CADacomb::GUID& targetGuid)
{
    currentGuid = targetGuid;
    needsSync   = true;
}

void JointBreakEditWindow::dispatchUpdate()
{
    CADacomb::GUID guid      = currentGuid;
    bool           enabled   = cachedEnabled;
    double         maxForce  = static_cast<double>(cachedMaxForce);
    double         maxTorque = static_cast<double>(cachedMaxTorque);
    defer->defer(
      [this, guid, enabled, maxForce, maxTorque]()
      {
          gatedDatabase->execute({
            {      "type", "UpdateJointBreak" },
            {   "version",                  1 },
            {     "asset",    guid.toString() },
            {   "enabled",            enabled },
            {  "maxForce",           maxForce },
            { "maxTorque",          maxTorque }
          });
      });
}

void JointBreakEditWindow::render()
{
    if (!openState || !gatedDatabase || !defer)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(320.0f, 220.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Joint Break", &openState))
    {
        handleEscapeClose();

        nlohmann::json assetsJson = gatedDatabase
                                      ->execute({
                                        {    "type", "GetAssets" },
                                        { "version",           1 }
        })
                                      .toJson();
        if (assetsJson.at("type").get<std::string>() != "GetAssets")
        {
            ImGui::End();
            return;
        }

        std::vector<nlohmann::json> breaks;
        for (const nlohmann::json& asset : assetsJson.at("assets"))
        {
            if (asset.at("type").get<std::string>() == "JointBreakResource")
            {
                breaks.push_back(asset);
            }
        }

        if (breaks.empty())
        {
            ImGui::TextDisabled("No JointBreak resources in project.");
            ImGui::End();
            return;
        }

        int activeIdx = -1;
        for (size_t i = 0; i < breaks.size(); i++)
        {
            if (CADacomb::GUID(breaks[i].at("assetGuid").get<std::string>()) == currentGuid)
            {
                activeIdx = static_cast<int>(i);
                break;
            }
        }
        if (activeIdx < 0)
        {
            activeIdx   = 0;
            currentGuid = CADacomb::GUID(breaks[0].at("assetGuid").get<std::string>());
            needsSync   = true;
        }

        std::string previewName = breaks[static_cast<size_t>(activeIdx)].at("name").get<std::string>();
        if (previewName.empty())
        {
            previewName = "JointBreak";
        }
        if (ImGui::BeginCombo("Resource", previewName.c_str()))
        {
            for (const nlohmann::json& item : breaks)
            {
                CADacomb::GUID itemGuid  = CADacomb::GUID(item.at("assetGuid").get<std::string>());
                std::string    itemName  = item.at("name").get<std::string>();
                std::string    itemLabel = (itemName.empty() ? "JointBreak" : itemName) + "##" + itemGuid.toString();
                if (ImGui::Selectable(itemLabel.c_str(), itemGuid == currentGuid))
                {
                    currentGuid = itemGuid;
                    needsSync   = true;
                }
            }
            ImGui::EndCombo();
        }

        if (needsSync)
        {
            nlohmann::json res = gatedDatabase
                                   ->execute({
                                     {    "type",        "GetJointBreak" },
                                     { "version",                      1 },
                                     {   "asset", currentGuid.toString() }
            })
                                   .toJson();
            if (res.at("type").get<std::string>() == "GetJointBreak")
            {
                cachedEnabled   = res.at("enabled").get<bool>();
                cachedMaxForce  = static_cast<float>(res.at("maxForce").get<double>());
                cachedMaxTorque = static_cast<float>(res.at("maxTorque").get<double>());
            }
            needsSync = false;
        }

        bool changed = false;
        changed |= ImGui::Checkbox("Breakable", &cachedEnabled);
        if (cachedEnabled)
        {
            changed |= ImGui::DragFloat("Max Force (N)", &cachedMaxForce, 10.0f, 0.0f, 1000000.0f);
            changed |= ImGui::DragFloat("Max Torque (Nm)", &cachedMaxTorque, 5.0f, 0.0f, 1000000.0f);
        }

        if (changed)
        {
            dispatchUpdate();
        }

        ImGui::Separator();
        if (ImGui::Button("Remove", ImVec2(90.0f, 0.0f)))
        {
            CADacomb::GUID toDelete = currentGuid;
            defer->defer(
              [this, toDelete]()
              {
                  gatedDatabase->execute({
                    {      "type",       "RemoveAsset" },
                    {   "version",                   1 },
                    { "assetGuid", toDelete.toString() }
                  });
              });
            currentGuid = CADacomb::GUID();
            needsSync   = true;
        }
        ImGui::SameLine();
        if (ImGui::Button("Close", ImVec2(90.0f, 0.0f)))
        {
            close();
        }
    }
    ImGui::End();
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("JointBreakEditWindow/TypeAndDescription")
{
    JointBreakEditWindow window;
    CHECK(window.getType() == "JointBreakEdit");
    CHECK(window.getDescription().find("Window: JointBreakEdit") != std::string::npos);
}
#endif
