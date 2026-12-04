#include "Windows/ProjectExplorer/ProjectWindowNew.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "Execution/GatedDatabase.h"
#include "Windows/Asset/RigidBodyEditWindow.h"
#include "Windows/Asset/SoftBodyEditWindow.h"
#include "Windows/Asset/TextNoteEditWindow.h"
#include "Windows/Windows.h"

#include <cstring>
#include <imgui.h>

ProjectWindowNew::ProjectWindowNew() {}

ProjectWindowNew::~ProjectWindowNew() {}

std::string ProjectWindowNew::getType() const
{
    return "ProjectWindowNew";
}

std::string ProjectWindowNew::getDescription() const
{
    return "Window: ProjectWindowNew\n"
           "Title: Project Explorer (New)\n"
           "Purpose: Classic tree-view SceneGraph explorer displaying the Scene hierarchy, unattached free nodes, ports, and links.\n\n"
           "Controls:\n"
           "  - Filter: Substring search across asset names and types\n"
           "  - Show Ports: Toggles inline colored port slots and Link entries\n"
           "  - Drag Mode (Attach / Link): Controls connection mode when dragging assets onto nodes or ports\n"
           "  - Right-Click Node: Rename, Duplicate, Visibility (single/subtree), Detach, Remove (subtree)\n\n"
           "Dispatched Commands: GetSceneGraph, GetAssets, GetSelectedAssets, CanConnectPorts, ConnectPorts, DisconnectPorts, RenameAsset, DuplicateAsset, RemoveAsset, SetAssetVisibility, "
           "SelectAsset";
}

void ProjectWindowNew::render()
{
    if (!openState)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(340.0f, 640.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Project Explorer (New)", &openState))
    {
        handleEscapeClose();
        renderToolbar();
        ImGui::Separator();

        viewModel.refresh(*gatedDatabase);

        if (ImGui::BeginChild("ProjectExplorerTree", ImVec2(0.0f, 0.0f), false))
        {
            treeRenderer.render(*gatedDatabase, viewModel);

            CADacomb::GUID clickedNode;
            if (treeRenderer.consumeRightClickNode(clickedNode))
            {
                contextNode = clickedNode;
                ImGui::OpenPopup("ProjectWindowNewContextMenu");
            }

            renderContextMenu();
            renderRenamePopup();
        }
        ImGui::EndChild();
    }
    ImGui::End();
}

void ProjectWindowNew::renderToolbar()
{
    char buffer[256];
    std::strncpy(buffer, filterBuffer.c_str(), sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';

    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::InputTextWithHint("##Filter", "Filter...", buffer, sizeof(buffer)))
    {
        filterBuffer = std::string(buffer);
        treeRenderer.setFilter(filterBuffer);
    }

    bool showPorts = treeRenderer.getShowPorts();
    if (ImGui::Checkbox("Ports", &showPorts))
    {
        treeRenderer.setShowPorts(showPorts);
    }

    ImGui::SameLine();
    ImGui::TextDisabled("|");
    ImGui::SameLine();

    bool isAttachMode = treeRenderer.getConnectMode() == CADacomb::SceneGraph::ConnectionMode::Attach;
    if (ImGui::RadioButton("Attach", isAttachMode))
    {
        treeRenderer.setConnectMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("Link", !isAttachMode))
    {
        treeRenderer.setConnectMode(CADacomb::SceneGraph::ConnectionMode::Link);
    }
}

void ProjectWindowNew::renderContextMenu()
{
    if (!ImGui::BeginPopup("ProjectWindowNewContextMenu"))
    {
        return;
    }

    if (!viewModel.hasNode(contextNode))
    {
        ImGui::EndPopup();
        return;
    }

    const SceneGraphNodeItem& node = viewModel.getNodes()[viewModel.getNodeIndex(contextNode)];
    if (node.getIsRoot())
    {
        ImGui::TextDisabled("Scene Root");
        ImGui::EndPopup();
        return;
    }

    if (node.getAssetType() == "TextNote" && windows && ImGui::MenuItem("Edit Note..."))
    {
        windows->open("TextNoteEdit");
        auto editWindow = std::dynamic_pointer_cast<TextNoteEditWindow>(windows->get("TextNoteEdit"));
        if (editWindow)
        {
            editWindow->setTarget(contextNode);
        }
    }
    if (node.getAssetType() == "RigidBodyResource" && windows && ImGui::MenuItem("Edit RigidBody..."))
    {
        windows->open("RigidBodyEdit");
        auto editWindow = std::dynamic_pointer_cast<RigidBodyEditWindow>(windows->get("RigidBodyEdit"));
        if (editWindow)
        {
            editWindow->setTarget(contextNode);
        }
    }
    if (node.getAssetType() == "SoftBodyResource" && windows && ImGui::MenuItem("Edit SoftBody..."))
    {
        windows->open("SoftBodyEdit");
        auto editWindow = std::dynamic_pointer_cast<SoftBodyEditWindow>(windows->get("SoftBodyEdit"));
        if (editWindow)
        {
            editWindow->setTarget(contextNode);
        }
    }

    if (ImGui::MenuItem("Rename..."))
    {
        renameBuffer    = node.getName();
        openRenamePopup = true;
    }

    if (ImGui::MenuItem("Duplicate"))
    {
        gatedDatabase->execute({
          {    "type",       "DuplicateAsset" },
          { "version",                      1 },
          {   "asset", contextNode.toString() }
        });
    }

    if (ImGui::MenuItem(node.getVisible() ? "Hide" : "Show"))
    {
        gatedDatabase->execute({
          {      "type",   "SetAssetVisibility" },
          {   "version",                      1 },
          { "assetGuid", contextNode.toString() },
          {   "visible",     !node.getVisible() },
          { "recursive",                  false }
        });
    }

    if (ImGui::MenuItem(node.getVisible() ? "Hide Subtree" : "Show Subtree"))
    {
        gatedDatabase->execute({
          {      "type",   "SetAssetVisibility" },
          {   "version",                      1 },
          { "assetGuid", contextNode.toString() },
          {   "visible",     !node.getVisible() },
          { "recursive",                   true }
        });
    }

    CADacomb::GUID parentAttach = viewModel.findParentAttachment(contextNode);
    if (!parentAttach.isEmpty() && ImGui::MenuItem("Detach"))
    {
        gatedDatabase->execute({
          {       "type",       "DisconnectPorts" },
          {    "version",                       1 },
          { "connection", parentAttach.toString() }
        });
    }

    ImGui::Separator();

    if (ImGui::MenuItem("Remove (Subtree)"))
    {
        gatedDatabase->execute({
          {      "type",          "RemoveAsset" },
          {   "version",                      1 },
          { "assetGuid", contextNode.toString() }
        });
    }

    ImGui::EndPopup();
}

void ProjectWindowNew::renderRenamePopup()
{
    if (openRenamePopup)
    {
        ImGui::OpenPopup("Rename Asset##ProjectWindowNew");
        openRenamePopup = false;
    }

    if (!ImGui::BeginPopupModal("Rename Asset##ProjectWindowNew", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        return;
    }

    char buffer[256];
    std::strncpy(buffer, renameBuffer.c_str(), sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';

    bool submitted = ImGui::InputText("Name", buffer, sizeof(buffer), ImGuiInputTextFlags_EnterReturnsTrue);
    renameBuffer   = std::string(buffer);

    if (submitted || ImGui::Button("OK"))
    {
        gatedDatabase->execute({
          {    "type",          "RenameAsset" },
          { "version",                      1 },
          {   "asset", contextNode.toString() },
          {    "name",           renameBuffer }
        });
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel"))
    {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}
