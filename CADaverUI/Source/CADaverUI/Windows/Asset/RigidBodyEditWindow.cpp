#include "Windows/Asset/RigidBodyEditWindow.h"

#include "Core/Execution/Defer.h"
#include "Core/Execution/GatedDatabase.h"

#include <imgui.h>
#include <vector>

RigidBodyEditWindow::RigidBodyEditWindow() {}

RigidBodyEditWindow::~RigidBodyEditWindow() {}

std::string RigidBodyEditWindow::getType() const
{
    return "RigidBodyEdit";
}

std::string RigidBodyEditWindow::getDescription() const
{
    return "Window: RigidBodyEdit\n"
           "Title: RigidBody\n"
           "Purpose: Small dialog for viewing and editing RigidBodyResource instances, including whether the body is static.\n\n"
           "Parameters:\n"
           "  - RigidBody: ComboBox selecting the RigidBodyResource within the project\n"
           "  - Static: Checkbox controlling whether the rigid body is static (immovable) or dynamic\n\n"
           "Dispatched Commands: CreateRigidBody, GetRigidBody, UpdateRigidBody, RemoveAsset";
}

void RigidBodyEditWindow::setTarget(const CADacomb::GUID& targetBodyGuid)
{
    currentBodyGuid = targetBodyGuid;
    needsSync       = true;
}

void RigidBodyEditWindow::render()
{
    if (!openState || !gatedDatabase || !defer)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(320.0f, 180.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("RigidBody", &openState))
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

        std::vector<nlohmann::json> bodies;
        for (const nlohmann::json& asset : assetsJson.at("assets"))
        {
            if (asset.at("type").get<std::string>() == "RigidBodyResource")
            {
                bodies.push_back(asset);
            }
        }

        if (bodies.empty())
        {
            ImGui::Spacing();
            ImGui::TextDisabled("No RigidBody resources in project.");
            ImGui::Spacing();

            if (ImGui::Button("New RigidBody", ImVec2(130.0f, 0.0f)))
            {
                defer->defer(
                  [this]()
                  {
                      nlohmann::json res = gatedDatabase
                                             ->execute({
                                               {     "type", "CreateRigidBody" },
                                               {  "version",                 1 },
                                               {     "name",       "RigidBody" },
                                               { "isStatic",             false },
                                               {   "target",                "" }
                      })
                                             .toJson();
                      if (res.at("type").get<std::string>() == "CreateRigidBody")
                      {
                          currentBodyGuid = CADacomb::GUID(res.at("asset").get<std::string>());
                          needsSync       = true;
                      }
                  });
            }

            ImGui::End();
            return;
        }

        int activeIdx = -1;
        for (size_t i = 0; i < bodies.size(); i++)
        {
            if (CADacomb::GUID(bodies[i].at("assetGuid").get<std::string>()) == currentBodyGuid)
            {
                activeIdx = static_cast<int>(i);
                break;
            }
        }

        if (activeIdx < 0)
        {
            activeIdx       = 0;
            currentBodyGuid = CADacomb::GUID(bodies[0].at("assetGuid").get<std::string>());
            needsSync       = true;
        }

        const nlohmann::json& activeBody  = bodies[static_cast<size_t>(activeIdx)];
        std::string           previewName = activeBody.at("name").get<std::string>();
        if (previewName.empty())
        {
            previewName = "RigidBody";
        }
        if (ImGui::BeginCombo("RigidBody", previewName.c_str()))
        {
            for (const nlohmann::json& body : bodies)
            {
                CADacomb::GUID bodyGuid   = CADacomb::GUID(body.at("assetGuid").get<std::string>());
                std::string    bodyName   = body.at("name").get<std::string>();
                bool           isSelected = (bodyGuid == currentBodyGuid);
                std::string    itemLabel  = (bodyName.empty() ? "RigidBody" : bodyName) + "##" + bodyGuid.toString();
                if (ImGui::Selectable(itemLabel.c_str(), isSelected))
                {
                    currentBodyGuid = bodyGuid;
                    needsSync       = true;
                }
            }
            ImGui::EndCombo();
        }

        if (needsSync)
        {
            nlohmann::json bodyRes = gatedDatabase
                                       ->execute({
                                         {    "type",             "GetRigidBody" },
                                         { "version",                          1 },
                                         {   "asset", currentBodyGuid.toString() }
            })
                                       .toJson();
            if (bodyRes.at("type").get<std::string>() == "GetRigidBody")
            {
                cachedStatic = bodyRes.at("isStatic").get<bool>();
            }
            needsSync = false;
        }

        ImGui::Spacing();
        if (ImGui::Checkbox("Static", &cachedStatic))
        {
            CADacomb::GUID bodyToUpdate = currentBodyGuid;
            bool           updatedStat  = cachedStatic;
            defer->defer(
              [this, bodyToUpdate, updatedStat]()
              {
                  gatedDatabase->execute({
                    {     "type",       "UpdateRigidBody" },
                    {  "version",                       1 },
                    {    "asset", bodyToUpdate.toString() },
                    { "isStatic",             updatedStat }
                  });
              });
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button("Remove", ImVec2(90.0f, 0.0f)))
        {
            CADacomb::GUID bodyToDelete = currentBodyGuid;
            defer->defer(
              [this, bodyToDelete]()
              {
                  gatedDatabase->execute({
                    {      "type",           "RemoveAsset" },
                    {   "version",                       1 },
                    { "assetGuid", bodyToDelete.toString() }
                  });
              });
            currentBodyGuid = CADacomb::GUID();
            needsSync       = true;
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

TEST_CASE("RigidBodyEditWindow/TypeAndDescription")
{
    RigidBodyEditWindow window;
    CHECK(window.getType() == "RigidBodyEdit");
    CHECK(window.getDescription().find("Window: RigidBodyEdit") != std::string::npos);
    CHECK(window.getDescription().find("Static") != std::string::npos);
}
#endif
