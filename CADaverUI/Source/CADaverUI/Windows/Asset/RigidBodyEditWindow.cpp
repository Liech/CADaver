#include "Windows/Asset/RigidBodyEditWindow.h"

#include "CADaverClient/Execution/Defer.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Physics/RigidBody/RigidBodyAsset.h"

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
           "Purpose: Small dialog for viewing and editing RigidBodyAsset instances, including whether the body is static.\n\n"
           "Parameters:\n"
           "  - RigidBody: ComboBox selecting the RigidBodyAsset within the project\n"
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
    const ProjectReadView* readView = getReadView();
    if (!isOpen() || !readView)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(320.0f, 180.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("RigidBody"))
    {
        handleEscapeClose();

        std::vector<const RigidBodyAsset*> bodies;
        for (const std::shared_ptr<const Asset>& asset : readView->getProject().getAssets())
        {
            if (!asset)
            {
                continue;
            }
            if (const auto* body = dynamic_cast<const RigidBodyAsset*>(readView->tryGetAsset(asset->getId())))
            {
                bodies.push_back(body);
            }
        }

        if (bodies.empty())
        {
            ImGui::Spacing();
            ImGui::TextDisabled("No RigidBody assets in project.");
            ImGui::Spacing();

            if (ImGui::Button("New RigidBody", ImVec2(130.0f, 0.0f)))
            {
                deferCommand(
                  {
                    {     "type", "CreateRigidBody" },
                    {  "version",                 1 },
                    {     "name",       "RigidBody" },
                    { "isStatic",             false }
                },
                  [this](const Polyglot::Node& result)
                  {
                      nlohmann::json res = result.toJson();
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
            if (bodies[i]->getId() == currentBodyGuid)
            {
                activeIdx = static_cast<int>(i);
                break;
            }
        }

        if (activeIdx < 0)
        {
            activeIdx       = 0;
            currentBodyGuid = bodies[0]->getId();
            needsSync       = true;
        }

        const RigidBodyAsset* activeBody  = bodies[static_cast<size_t>(activeIdx)];
        std::string           previewName = activeBody->getName();
        if (previewName.empty())
        {
            previewName = "RigidBody";
        }
        if (ImGui::BeginCombo("RigidBody", previewName.c_str()))
        {
            for (const RigidBodyAsset* body : bodies)
            {
                const CADacomb::GUID& bodyGuid   = body->getId();
                const std::string&    bodyName   = body->getName();
                bool                  isSelected = (bodyGuid == currentBodyGuid);
                std::string           itemLabel  = (bodyName.empty() ? "RigidBody" : bodyName) + "##" + bodyGuid.toString();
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
            cachedStatic = activeBody->isStatic();
            needsSync    = false;
        }

        ImGui::Spacing();
        if (ImGui::Checkbox("Static", &cachedStatic))
        {
            enqueueCommand({
              {     "type",          "UpdateRigidBody" },
              {  "version",                          1 },
              {    "asset", currentBodyGuid.toString() },
              { "isStatic",               cachedStatic }
            });
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button("Remove", ImVec2(90.0f, 0.0f)))
        {
            enqueueCommand({
              {      "type",              "RemoveAsset" },
              {   "version",                          1 },
              { "assetGuid", currentBodyGuid.toString() }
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
