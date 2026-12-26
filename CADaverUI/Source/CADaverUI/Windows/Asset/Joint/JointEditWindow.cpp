#include "Windows/Asset/Joint/JointEditWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"

#include <array>
#include <imgui.h>
#include <vector>

JointEditWindow::JointEditWindow() {}

JointEditWindow::~JointEditWindow() {}

std::string JointEditWindow::getType() const
{
    return "JointEdit";
}

std::string JointEditWindow::getDescription() const
{
    return "Window: JointEdit\nTitle: Joint\nPurpose: Dialog for viewing and editing JointAsset preset, swing type, and enabled state.\n"
           "Dispatched Commands: CreateJoint, GetJoint, UpdateJoint, RemoveAsset";
}

void JointEditWindow::setTarget(const CADacomb::GUID& targetGuid)
{
    currentGuid = targetGuid;
    needsSync   = true;
}

void JointEditWindow::dispatchUpdate()
{
    CADacomb::GUID guidToUpdate = currentGuid;
    std::string    preset       = cachedPreset;
    std::string    swingType    = cachedSwingType;
    bool           enabled      = cachedEnabled;
    defer->defer(
      [this, guidToUpdate, preset, swingType, enabled]()
      {
          gatedDatabase->execute({
            {      "type",           "UpdateJoint" },
            {   "version",                       1 },
            {     "asset", guidToUpdate.toString() },
            {    "preset",                  preset },
            { "swingType",               swingType },
            {   "enabled",                 enabled }
          });
      });
}

void JointEditWindow::render()
{
    if (!openState || !gatedDatabase || !defer)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(340.0f, 230.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Joint", &openState))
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

        std::vector<nlohmann::json> joints;
        for (const nlohmann::json& asset : assetsJson.at("assets"))
        {
            if (asset.at("type").get<std::string>() == "Joint")
            {
                joints.push_back(asset);
            }
        }

        if (joints.empty())
        {
            ImGui::TextDisabled("No Joint assets in project.");
            if (ImGui::Button("New Joint", ImVec2(120.0f, 0.0f)))
            {
                defer->defer(
                  [this]()
                  {
                      nlohmann::json res = gatedDatabase
                                             ->execute({
                                               {      "type", "CreateJoint" },
                                               {   "version",             1 },
                                               {      "name",       "Joint" },
                                               {    "preset",       "Hinge" },
                                               { "swingType",     "Pyramid" },
                                               {    "parent",            "" }
                      })
                                             .toJson();
                      if (res.at("type").get<std::string>() == "CreateJoint")
                      {
                          currentGuid = CADacomb::GUID(res.at("asset").get<std::string>());
                          needsSync   = true;
                      }
                  });
            }
            ImGui::End();
            return;
        }

        int activeIdx = -1;
        for (size_t i = 0; i < joints.size(); i++)
        {
            if (CADacomb::GUID(joints[i].at("assetGuid").get<std::string>()) == currentGuid)
            {
                activeIdx = static_cast<int>(i);
                break;
            }
        }
        if (activeIdx < 0)
        {
            activeIdx   = 0;
            currentGuid = CADacomb::GUID(joints[0].at("assetGuid").get<std::string>());
            needsSync   = true;
        }

        std::string previewName = joints[static_cast<size_t>(activeIdx)].at("name").get<std::string>();
        if (previewName.empty())
        {
            previewName = "Joint";
        }
        if (ImGui::BeginCombo("Joint", previewName.c_str()))
        {
            for (const nlohmann::json& item : joints)
            {
                CADacomb::GUID itemGuid  = CADacomb::GUID(item.at("assetGuid").get<std::string>());
                std::string    itemName  = item.at("name").get<std::string>();
                std::string    itemLabel = (itemName.empty() ? "Joint" : itemName) + "##" + itemGuid.toString();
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
                                     {    "type",             "GetJoint" },
                                     { "version",                      1 },
                                     {   "asset", currentGuid.toString() }
            })
                                   .toJson();
            if (res.at("type").get<std::string>() == "GetJoint")
            {
                cachedPreset    = res.at("preset").get<std::string>();
                cachedSwingType = res.at("swingType").get<std::string>();
                cachedEnabled   = res.at("enabled").get<bool>();
            }
            needsSync = false;
        }

        std::array<std::string, 6> presets = { "Fixed", "Hinge", "Slider", "BallSocket", "SwingTwistCone", "Free" };
        if (ImGui::BeginCombo("Preset", cachedPreset.c_str()))
        {
            for (const std::string& p : presets)
            {
                if (ImGui::Selectable(p.c_str(), p == cachedPreset))
                {
                    cachedPreset = p;
                    if (cachedPreset == "SwingTwistCone")
                    {
                        cachedSwingType = "Cone";
                    }
                    dispatchUpdate();
                }
            }
            ImGui::EndCombo();
        }

        std::array<std::string, 2> swingTypes = { "Pyramid", "Cone" };
        if (ImGui::BeginCombo("Swing Type", cachedSwingType.c_str()))
        {
            for (const std::string& st : swingTypes)
            {
                if (ImGui::Selectable(st.c_str(), st == cachedSwingType))
                {
                    cachedSwingType = st;
                    dispatchUpdate();
                }
            }
            ImGui::EndCombo();
        }

        if (ImGui::Checkbox("Enabled", &cachedEnabled))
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

TEST_CASE("JointEditWindow/TypeAndDescription")
{
    JointEditWindow window;
    CHECK(window.getType() == "JointEdit");
    CHECK(window.getDescription().find("Window: JointEdit") != std::string::npos);
}
#endif
