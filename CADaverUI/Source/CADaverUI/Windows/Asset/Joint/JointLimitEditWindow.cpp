#include "Windows/Asset/Joint/JointLimitEditWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"

#include <array>
#include <imgui.h>
#include <vector>

JointLimitEditWindow::JointLimitEditWindow() {}

JointLimitEditWindow::~JointLimitEditWindow() {}

std::string JointLimitEditWindow::getType() const
{
    return "JointLimitEdit";
}

std::string JointLimitEditWindow::getDescription() const
{
    return "Window: JointLimitEdit\nTitle: Joint Limit\nPurpose: Dialog for editing per-axis hard/soft limits and friction on a JointLimitResource.\n"
           "Dispatched Commands: CreateJointLimit, GetJointLimit, UpdateJointLimit, RemoveAsset";
}

void JointLimitEditWindow::setTarget(const CADacomb::GUID& targetGuid)
{
    currentGuid = targetGuid;
    needsSync   = true;
}

void JointLimitEditWindow::dispatchUpdate()
{
    CADacomb::GUID guid      = currentGuid;
    std::string    axis      = cachedAxis;
    std::string    hardMode  = cachedHardMode;
    double         hardMin   = static_cast<double>(cachedHardMin);
    double         hardMax   = static_cast<double>(cachedHardMax);
    bool           softEn    = cachedSoftEnabled;
    double         softMin   = static_cast<double>(cachedSoftMin);
    double         softMax   = static_cast<double>(cachedSoftMax);
    double         softStiff = static_cast<double>(cachedSoftStiffness);
    double         softDamp  = static_cast<double>(cachedSoftDamping);
    double         friction  = static_cast<double>(cachedFriction);
    defer->defer(
      [this, guid, axis, hardMode, hardMin, hardMax, softEn, softMin, softMax, softStiff, softDamp, friction]()
      {
          gatedDatabase->execute({
            {          "type", "UpdateJointLimit" },
            {       "version",                  1 },
            {         "asset",    guid.toString() },
            {          "axis",               axis },
            {      "hardMode",           hardMode },
            {       "hardMin",            hardMin },
            {       "hardMax",            hardMax },
            {   "softEnabled",             softEn },
            {       "softMin",            softMin },
            {       "softMax",            softMax },
            { "softStiffness",          softStiff },
            {   "softDamping",           softDamp },
            {      "friction",           friction }
          });
      });
}

void JointLimitEditWindow::render()
{
    if (!openState || !gatedDatabase || !defer)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(360.0f, 360.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Joint Limit", &openState))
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

        std::vector<nlohmann::json> limits;
        for (const nlohmann::json& asset : assetsJson.at("assets"))
        {
            if (asset.at("type").get<std::string>() == "JointLimitResource")
            {
                limits.push_back(asset);
            }
        }

        if (limits.empty())
        {
            ImGui::TextDisabled("No JointLimit resources in project.");
            ImGui::End();
            return;
        }

        int activeIdx = -1;
        for (size_t i = 0; i < limits.size(); i++)
        {
            if (CADacomb::GUID(limits[i].at("assetGuid").get<std::string>()) == currentGuid)
            {
                activeIdx = static_cast<int>(i);
                break;
            }
        }
        if (activeIdx < 0)
        {
            activeIdx   = 0;
            currentGuid = CADacomb::GUID(limits[0].at("assetGuid").get<std::string>());
            needsSync   = true;
        }

        std::string previewName = limits[static_cast<size_t>(activeIdx)].at("name").get<std::string>();
        if (previewName.empty())
        {
            previewName = "JointLimit";
        }
        if (ImGui::BeginCombo("Resource", previewName.c_str()))
        {
            for (const nlohmann::json& item : limits)
            {
                CADacomb::GUID itemGuid  = CADacomb::GUID(item.at("assetGuid").get<std::string>());
                std::string    itemName  = item.at("name").get<std::string>();
                std::string    itemLabel = (itemName.empty() ? "JointLimit" : itemName) + "##" + itemGuid.toString();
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
                                     {    "type",        "GetJointLimit" },
                                     { "version",                      1 },
                                     {   "asset", currentGuid.toString() }
            })
                                   .toJson();
            if (res.at("type").get<std::string>() == "GetJointLimit")
            {
                cachedAxis          = res.at("axis").get<std::string>();
                cachedHardMode      = res.at("hardMode").get<std::string>();
                cachedHardMin       = static_cast<float>(res.at("hardMin").get<double>());
                cachedHardMax       = static_cast<float>(res.at("hardMax").get<double>());
                cachedSoftEnabled   = res.at("softEnabled").get<bool>();
                cachedSoftMin       = static_cast<float>(res.at("softMin").get<double>());
                cachedSoftMax       = static_cast<float>(res.at("softMax").get<double>());
                cachedSoftStiffness = static_cast<float>(res.at("softStiffness").get<double>());
                cachedSoftDamping   = static_cast<float>(res.at("softDamping").get<double>());
                cachedFriction      = static_cast<float>(res.at("friction").get<double>());
            }
            needsSync = false;
        }

        bool                       changed = false;
        std::array<std::string, 6> axes    = { "LinearX", "LinearY", "LinearZ", "AngularX", "AngularY", "AngularZ" };
        if (ImGui::BeginCombo("Axis", cachedAxis.c_str()))
        {
            for (const std::string& a : axes)
            {
                if (ImGui::Selectable(a.c_str(), a == cachedAxis))
                {
                    cachedAxis = a;
                    changed    = true;
                }
            }
            ImGui::EndCombo();
        }

        std::array<std::string, 3> modes = { "Free", "Locked", "Limited" };
        if (ImGui::BeginCombo("Hard Mode", cachedHardMode.c_str()))
        {
            for (const std::string& m : modes)
            {
                if (ImGui::Selectable(m.c_str(), m == cachedHardMode))
                {
                    cachedHardMode = m;
                    changed        = true;
                }
            }
            ImGui::EndCombo();
        }

        if (cachedHardMode == "Limited")
        {
            changed |= ImGui::DragFloat("Hard Min", &cachedHardMin, 0.05f);
            changed |= ImGui::DragFloat("Hard Max", &cachedHardMax, 0.05f);
        }

        ImGui::Separator();
        changed |= ImGui::Checkbox("Soft Limit Enabled", &cachedSoftEnabled);
        if (cachedSoftEnabled)
        {
            changed |= ImGui::DragFloat("Soft Min", &cachedSoftMin, 0.05f);
            changed |= ImGui::DragFloat("Soft Max", &cachedSoftMax, 0.05f);
            changed |= ImGui::DragFloat("Soft Stiffness", &cachedSoftStiffness, 1.0f, 0.0f, 100000.0f);
            changed |= ImGui::DragFloat("Soft Damping", &cachedSoftDamping, 0.5f, 0.0f, 10000.0f);
        }

        ImGui::Separator();
        changed |= ImGui::DragFloat("Friction", &cachedFriction, 0.1f, 0.0f, 10000.0f);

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

TEST_CASE("JointLimitEditWindow/TypeAndDescription")
{
    JointLimitEditWindow window;
    CHECK(window.getType() == "JointLimitEdit");
    CHECK(window.getDescription().find("Window: JointLimitEdit") != std::string::npos);
}
#endif
